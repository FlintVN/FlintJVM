#include "flint.h"
#include "flint_java_string.h"
#include "flint_native_common.h"
#include "flint_system_api.h"
#include "flint_native_tls_socket.h"

#if FLINT_API_NET_ENABLED

#define TLS_MAX_PACKET      16384
#define TLS_MAX_HOST_LEN    255

namespace Tls = FlintAPI::TlsSocket;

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

static void closeHandle(void *handle) {
    Tls::close((Tls::TlsHandle)handle, false);
}

static Hook *getHook(FNIEnv *env, jobject tlsObj, bool throwable) {
    int64_t handle = tlsObj->getFieldByIndex(0)->getInt64();
    if (handle == -1 || handle == 0) {
        if (throwable)
            env->throwNew(env->findClass("java/io/IOException"), "Socket closed");
        return NULL;
    }
    return (Hook *)(uintptr_t)handle;
}

jlong NativeTlsSocket_Open(FNIEnv *env, jstring host, jint port, jbyteArray caBundle, jint timeout) {
    if (host == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "host cannot be null");
        return 0;
    }
    if (caBundle == NULL || caBundle->getLength() == 0) {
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

    uint32_t timeoutMs = timeout == -1 ? 0 : timeout > 0 ? (uint32_t)timeout : FLINT_TLS_DEFAULT_OPEN_TIMEOUT_MS;
    Tls::TlsError err = Tls::ERR_OK;
    Tls::TlsHandle sock = Tls::open(hostBuf, (uint16_t)port, timeoutMs, (const uint8_t *)caBundle->getData(), caBundle->getLength(), &err);
    if (sock != NULL) {
        Hook *hook = ((FExec *)env)->getFlint()->addShutdownHook((FExec *)env, (void *)(uintptr_t)sock, closeHandle);
        if (hook != NULL)
            return (jlong)(int64_t)(uintptr_t)hook;
        closeHandle(sock);
        throwIOException(env, "Cannot register TLS shutdown hook", Tls::ERR_NO_MEM);
        return 0;
    }
    throwIOException(env, "TLS connect failed", err != Tls::ERR_OK ? err : Tls::ERR_HANDSHAKE);
    return 0;
}

jint NativeTlsSocket_Read(FNIEnv *env, jobject tlsObj, jbyteArray b, jint off, jint len) {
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

    Hook *hook = getHook(env, tlsObj, true);
    if (hook == NULL)
        return -1;
    int32_t n = Tls::read((Tls::TlsHandle)hook->getHandle(), (uint8_t *)&b->getData()[off], (uint32_t)len);

    if (n >= 0)
        return n;
    if (n == Tls::ERR_CONN_CLOSED)
        return -1;
    throwIOException(env, "TLS read failed", n);
    return -1;
}

jvoid NativeTlsSocket_Write(FNIEnv *env, jobject tlsObj, jbyteArray b, jint off, jint len) {
    if (b == NULL)
        return env->throwNew(env->findClass("java/lang/NullPointerException"));
    if (!CheckArrayIndexSize(env, b, off, len))
        return;
    if (len == 0)
        return;

    Hook *hook = getHook(env, tlsObj, true);
    if (hook == NULL)
        return;
    Tls::TlsError rc = Tls::write((Tls::TlsHandle)hook->getHandle(), (const uint8_t *)&b->getData()[off], (uint32_t)len);

    if (rc < 0)
        throwIOException(env, "TLS write failed", rc);
}

jobjectArray NativeTlsSocket_GetSessionInfo(FNIEnv *env, jobject tlsObj) {
    Hook *hook = getHook(env, tlsObj, true);
    if (hook == NULL)
        return NULL;

    Tls::TlsSessionInfo *info = (Tls::TlsSessionInfo *)FlintAPI::System::malloc(sizeof(Tls::TlsSessionInfo));
    if (info == NULL) {
        env->throwNew(env->findClass("java/lang/OutOfMemoryError"));
        return NULL;
    }
    Tls::getSessionInfo((Tls::TlsHandle)hook->getHandle(), info);

    jobjectArray arr = env->newObjectArray(((FExec *)env)->getFlint()->getClassOfString((FExec *)env), 9);
    if (arr == NULL) {
        FlintAPI::System::free(info);
        return NULL;
    }
    JObject **data = arr->getData();
    jstring items[9];
    items[0] = env->newString("%s", info->protocol);
    items[1] = env->newString("%s", info->cipherSuite);
    items[2] = env->newString("%s", info->subject);
    items[3] = env->newString("%s", info->issuer);
    items[4] = env->newString("%d", info->certVersion);
    items[5] = env->newString("%s", info->sigAlg);
    items[6] = env->newString("%s", info->serial);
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

jvoid NativeTlsSocket_Close(FNIEnv *env, jobject tlsObj) {
    Hook *hook = getHook(env, tlsObj, false);
    if (hook == NULL)
        return;
    void *handle = hook->getHandle();
    ((FExec *)env)->getFlint()->removeShutdownHook(hook);
    tlsObj->getFieldByIndex(0)->setInt64(-1);
    Tls::close((Tls::TlsHandle)handle, true);
}

#endif /* FLINT_API_NET_ENABLED */
