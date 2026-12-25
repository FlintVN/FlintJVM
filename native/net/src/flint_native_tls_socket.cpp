#include "flint.h"
#include "flint_java_string.h"
#include "flint_native_common.h"
#include "flint_system_api.h"
#include "flint_native_tls_socket.h"

#if FLINT_API_NET_ENABLED

#define TLS_MAX_PACKET      16384
#define TLS_MAX_HOST_LEN    255

namespace Tls = FlintAPI::TlsSocket;

struct TlsSlot {
    Tls::TlsHandle *sock;
    Flint *owner;
    Hook *hook;
    uint32_t handle;
    uint32_t refs;
    bool closing;
    bool notifyPeer;
};

static FMutex tlsSlotsLock;
static TlsSlot tlsSlots[FLINT_TLS_MAX_SOCKETS];

static const char *errorMessage(int err) {
    switch (err) {
        case Tls::ERR_OK:           return "OK";
        case Tls::ERR_NO_MEM:       return "out of memory";
        case Tls::ERR_DNS:          return "DNS lookup failed";
        case Tls::ERR_CONNECT:      return "TCP connect failed";
        case Tls::ERR_TLS_INIT:     return "TLS init failed";
        case Tls::ERR_HANDSHAKE:    return "TLS handshake failed";
        case Tls::ERR_CERT_VERIFY:  return "server certificate verification failed";
        case Tls::ERR_SEND:         return "send failed";
        case Tls::ERR_RECV:         return "receive failed";
        case Tls::ERR_TIMEOUT:      return "timeout";
        case Tls::ERR_CONN_CLOSED:  return "connection closed by peer";
        case Tls::ERR_ABORTED:      return "aborted by callback";
        case Tls::ERR_INVALID_HOST: return "invalid host";
        default:                    return "unknown error";
    }
}

static void throwIOException(FNIEnv *env, const char *what, int err) {
    char msg[96];
    const char *detail = errorMessage(err);
    size_t n = 0;
    for (const char *p = what; *p && n < sizeof(msg) - 1; p++)
        msg[n++] = *p;
    if (n < sizeof(msg) - 3) {
        msg[n++] = ':';
        msg[n++] = ' ';
    }
    for (const char *p = detail ? detail : "unknown"; *p && n < sizeof(msg) - 1; p++)
        msg[n++] = (*p == '%') ? '_' : *p;
    msg[n] = '\0';
    const char *type = err == Tls::ERR_TIMEOUT ? "java/net/SocketTimeoutException" : "java/io/IOException";
    env->throwNew(env->findClass(type), msg);
}

static TlsSlot *findSlot(jlong handle) {
    if (handle <= 0 || handle > INT32_MAX)
        return NULL;
    uint32_t id = (uint32_t)handle;
    TlsSlot *slot = &tlsSlots[(id - 1) % FLINT_TLS_MAX_SOCKETS];
    return slot->handle == id ? slot : NULL;
}

static TlsSlot *reserveSlot(Flint *owner) {
    tlsSlotsLock.lock();
    for (uint32_t i = 0; i < FLINT_TLS_MAX_SOCKETS; ++i) {
        TlsSlot *slot = &tlsSlots[i];
        if (slot->owner == NULL) {
            uint32_t previous = slot->handle;
            slot->handle = previous == 0 || previous > (uint32_t)(INT32_MAX - FLINT_TLS_MAX_SOCKETS) ? i + 1 : previous + FLINT_TLS_MAX_SOCKETS;
            slot->owner = owner;
            tlsSlotsLock.unlock();
            return slot;
        }
    }
    tlsSlotsLock.unlock();
    return NULL;
}

static Tls::TlsHandle *clearSlot(TlsSlot *slot) {
    Tls::TlsHandle *sock = slot->sock;
    uint32_t handle = slot->handle;
    *slot = {};
    slot->handle = handle;
    return sock;
}

static Tls::TlsHandle *acquire(FNIEnv *env, jlong handle) {
    Flint *owner = ((FExec *)env)->getFlint();
    Tls::TlsHandle *sock = NULL;
    tlsSlotsLock.lock();
    TlsSlot *slot = findSlot(handle);
    if (slot != NULL && slot->owner == owner && slot->sock != NULL && !slot->closing) {
        slot->refs++;
        sock = slot->sock;
    }
    tlsSlotsLock.unlock();
    return sock;
}

static void release(jlong handle) {
    Tls::TlsHandle *toFree = NULL;
    bool notifyPeer = false;
    tlsSlotsLock.lock();
    TlsSlot *slot = findSlot(handle);
    if (slot != NULL && --slot->refs == 0 && slot->closing) {
        notifyPeer = slot->notifyPeer;
        toFree = clearSlot(slot);
    }
    tlsSlotsLock.unlock();
    if (toFree != NULL)
        Tls::close(toFree, notifyPeer);
}

static void closeHandle(Flint *owner, jlong handle) {
    Tls::TlsHandle *toFree = NULL;
    Hook *hook = NULL;
    if (owner != NULL)
        owner->lock();
    tlsSlotsLock.lock();
    TlsSlot *slot = findSlot(handle);
    if (slot != NULL && slot->sock != NULL && !slot->closing && (owner == NULL || slot->owner == owner)) {
        hook = slot->hook;
        slot->hook = NULL;
        slot->closing = true;
        slot->notifyPeer = owner != NULL;
        if (slot->refs == 0)
            toFree = clearSlot(slot);
    }
    tlsSlotsLock.unlock();
    if (owner != NULL) {
        if (hook != NULL)
            owner->removeShutdownHook(hook);
        owner->unlock();
    }
    if (toFree != NULL)
        Tls::close(toFree, owner != NULL);
}

static void closeOnShutdown(void *handle) {
    closeHandle(NULL, (jlong)(uintptr_t)handle);
}

jlong NativeTlsSocket_Open(FNIEnv *env, jstring host, jint port, jbyteArray caPem, jint timeout) {
    if (host == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "host cannot be null");
        return 0;
    }
    if (caPem == NULL || caPem->getLength() == 0) {
        env->throwNew(env->findClass("java/io/IOException"), "CA bundle is null or empty");
        return 0;
    }
    uint32_t hostLen = host->getLength();
    const char *ascii = host->getAscii();
    if (hostLen == 0 || hostLen > TLS_MAX_HOST_LEN || ascii == NULL || port <= 0 || port > 65535) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "Invalid host or port");
        return 0;
    }
    char hostBuf[TLS_MAX_HOST_LEN + 1];
    for (uint32_t i = 0; i < hostLen; i++) {
        char c = ascii[i];
        if (c <= ' ' || c > '~') {
            env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "Invalid host");
            return 0;
        }
        hostBuf[i] = c;
    }
    hostBuf[hostLen] = '\0';

    FExec *exec = (FExec *)env;
    Flint *owner = exec->getFlint();
    TlsSlot *slot = reserveSlot(owner);
    if (slot == NULL) {
        env->throwNew(env->findClass("java/io/IOException"), "Too many open TLS sockets");
        return 0;
    }

    uint32_t handle = slot->handle;
    uint32_t timeoutMs = timeout == -1 ? 0 : timeout > 0 ? (uint32_t)timeout : FLINT_TLS_DEFAULT_OPEN_TIMEOUT_MS;
    Tls::TlsHandle *sock = Tls::open(hostBuf, (uint16_t)port, timeoutMs, (const char *)caPem->getData(), caPem->getLength());
    if (sock != NULL) {
        owner->lock();
        Hook *hook = owner->addShutdownHook(exec, (void *)(uintptr_t)handle, closeOnShutdown);
        if (hook != NULL) {
            tlsSlotsLock.lock();
            slot->sock = sock;
            slot->hook = hook;
            tlsSlotsLock.unlock();
            owner->unlock();
            return (jlong)handle;
        }
        owner->unlock();
        Tls::close(sock, false);
        tlsSlotsLock.lock();
        clearSlot(slot);
        tlsSlotsLock.unlock();
        throwIOException(env, "Cannot register TLS shutdown hook", Tls::ERR_NO_MEM);
        return 0;
    }

    tlsSlotsLock.lock();
    clearSlot(slot);
    tlsSlotsLock.unlock();
    env->throwNew(env->findClass("java/io/IOException"), "TLS connect failed");
    return 0;
}

jint NativeTlsSocket_Read(FNIEnv *env, jlong handle, jbyteArray b, jint off, jint len) {
    if (b == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return -1;
    }
    if (!CheckArrayIndexSize(env, b, off, len))
        return -1;
    if (len == 0)
        return 0;
    if (len > TLS_MAX_PACKET)
        len = TLS_MAX_PACKET;

    Tls::TlsHandle *sock = acquire(env, handle);
    if (sock == NULL) {
        env->throwNew(env->findClass("java/io/IOException"), "Socket closed");
        return -1;
    }

    int32_t n = Tls::read(sock, (uint8_t *)&b->getData()[off], (uint32_t)len);
    release(handle);

    if (n >= 0)
        return n;
    if (n == Tls::ERR_CONN_CLOSED)
        return -1;
    throwIOException(env, "TLS read failed", n);
    return -1;
}

jvoid NativeTlsSocket_Write(FNIEnv *env, jlong handle, jbyteArray b, jint off, jint len) {
    if (b == NULL)
        return env->throwNew(env->findClass("java/lang/NullPointerException"));
    if (!CheckArrayIndexSize(env, b, off, len))
        return;
    if (len == 0)
        return;

    Tls::TlsHandle *sock = acquire(env, handle);
    if (sock == NULL)
        return env->throwNew(env->findClass("java/io/IOException"), "Socket closed");
    Tls::TlsError rc = Tls::write(sock, (const uint8_t *)&b->getData()[off], (uint32_t)len);
    release(handle);

    if (rc < 0)
        throwIOException(env, "TLS write failed", rc);
}

jobjectArray NativeTlsSocket_SessionInfo(FNIEnv *env, jlong handle) {
    Tls::TlsHandle *sock = acquire(env, handle);
    if (sock == NULL) {
        env->throwNew(env->findClass("java/io/IOException"), "Socket closed");
        return NULL;
    }

    Tls::TlsSessionInfo *info = (Tls::TlsSessionInfo *)FlintAPI::System::malloc(sizeof(Tls::TlsSessionInfo));
    if (info == NULL) {
        release(handle);
        env->throwNew(env->findClass("java/lang/OutOfMemoryError"));
        return NULL;
    }
    Tls::getSessionInfo(sock, info);
    release(handle);

    jobjectArray arr = env->newObjectArray(env->findClass("java/lang/String"), 9);
    if (arr == NULL) {
        FlintAPI::System::free(info);
        return NULL;
    }
    JObject **data = arr->getData();
    jstring items[9];
    items[0] = env->newString(info->protocol);
    items[1] = env->newString(info->cipherSuite);
    items[2] = env->newString(info->subject);
    items[3] = env->newString(info->issuer);
    items[4] = env->newString("%d", info->certVersion);
    items[5] = env->newString(info->sigAlg);
    items[6] = env->newString(info->serial);
    items[7] = env->newString("%lld", (long long)info->notBeforeMs);
    items[8] = env->newString("%lld", (long long)info->notAfterMs);
    FlintAPI::System::free(info);

    for (uint32_t i = 0; i < 9; i++) {
        if (items[i] == NULL) {
            for (uint32_t j = 0; j < 9; j++)
                if (items[j] != NULL) env->freeObject(items[j]);
            env->freeObject(arr);
            return NULL;
        }
    }
    for (uint32_t i = 0; i < 9; i++)
        data[i] = items[i];
    return arr;
}

jvoid NativeTlsSocket_Close(FNIEnv *env, jlong handle) {
    closeHandle(((FExec *)env)->getFlint(), handle);
}

#endif /* FLINT_API_NET_ENABLED */
