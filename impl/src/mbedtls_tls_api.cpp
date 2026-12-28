#include <limits.h>
#include <new>
#include <stdio.h>
#include <string.h>

#include "flint_mutex.h"
#include "flint_system_api.h"

#ifdef FLINT_API_NET_ENABLED

#include "mbedtls/build_info.h"
#include "mbedtls/net_sockets.h"
extern "C" {
#include "mbedtls/oid.h"
}
#include "mbedtls/platform.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"

#if defined(MBEDTLS_PLATFORM_MS_TIME_ALT)
#include "mbedtls/platform_time.h"
#endif

#if MBEDTLS_VERSION_MAJOR >= 4
#include "psa/crypto.h"
#else
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#if defined(MBEDTLS_PSA_CRYPTO_C)
#include "psa/crypto.h"
#endif
#endif

#ifndef FLINT_TLS_IO_TIMEOUT_MS
#define FLINT_TLS_IO_TIMEOUT_MS 15000u
#endif

#ifndef FLINT_TLS_MAX_HOST_LEN
#define FLINT_TLS_MAX_HOST_LEN 255u
#endif

#ifndef FLINT_TLS_CA_MAX_SIZE
#define FLINT_TLS_CA_MAX_SIZE (256u * 1024u)
#endif

namespace Net = FlintAPI::Socket;
namespace System = FlintAPI::System;
namespace Thread = FlintAPI::Thread;
namespace Tls = FlintAPI::TlsSocket;

class LockGuard {
public:
    explicit LockGuard(FMutex &m) : mutex(m) { mutex.lock(); }
    ~LockGuard() { mutex.unlock(); }

    LockGuard(const LockGuard &) = delete;
    LockGuard &operator=(const LockGuard &) = delete;

private:
    FMutex &mutex;
};

struct TlsPeerIp {
    uint8_t bytes[16];
    size_t len;
};

struct CaBundle {
    const uint8_t *data = NULL;
    size_t length = 0;
    uint32_t count = 0;

    static uint16_t read16(const uint8_t *p) {
        return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
    }

    static uint32_t read32(const uint8_t *p) {
        return (uint32_t)read16(p) | ((uint32_t)read16(p + 2) << 16);
    }

    struct Entry {
        const uint8_t *der;
        size_t length;
        const uint8_t *name;
        size_t nameLen;

        int compare(const uint8_t *other, size_t len) const {
            int cmp = memcmp(name, other, nameLen < len ? nameLen : len);
            return cmp != 0 ? cmp : (nameLen > len) - (nameLen < len);
        }
    };

    bool get(uint32_t i, Entry &entry) const {
        const uint8_t *p = data + 8 + (size_t)i * 8;
        size_t start = read32(p);
        size_t end = (i + 1 < count) ? read32(p + 8) : length;
        size_t offset = read16(p + 4);
        size_t len = read16(p + 6);
        if (start < 8 + (size_t)count * 8 || end > length || start >= end || len == 0 || offset + len > end - start)
            return false;
        entry = {data + start, end - start, data + start + offset, len};
        return true;
    }

    bool valid() {
        if (data == NULL || length < 16 || length > FLINT_TLS_CA_MAX_SIZE || memcmp(data, "FCA1", 4) != 0)
            return false;
        count = read32(data + 4);
        if (count == 0 || count > (length - 8) / 8 || read32(data + 8) != 8 + (size_t)count * 8)
            return false;
        Entry prev = {};
        for (uint32_t i = 0; i < count; ++i) {
            Entry cur;
            if (!get(i, cur) || (i > 0 && prev.compare(cur.name, cur.nameLen) > 0))
                return false;
            prev = cur;
        }
        return true;
    }
};

struct TlsSocketImpl {
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config config;
#if defined(MBEDTLS_X509_TRUSTED_CERTIFICATE_CALLBACK)
    CaBundle ca;
#else
    mbedtls_x509_crt ca;
#endif
    FMutex lock;
    TlsPeerIp peerIp;
    Net::SockHandle sock = NULL;
    bool handshaken = false;
    bool closed = false;
};

struct TlsCrypto {
#if MBEDTLS_VERSION_MAJOR < 4
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context drbg;
#endif
    bool initialized = false;
};

static FMutex initLock;
static FMutex cryptoLock;
static TlsCrypto tlsCrypto;

static constexpr uint32_t POLL_MS = 2;
static constexpr uint32_t IO_TIMEOUT_MS = FLINT_TLS_IO_TIMEOUT_MS != 0 ? FLINT_TLS_IO_TIMEOUT_MS : 10000u;
static constexpr uint32_t CLOSE_TIMEOUT_MS = 1000;

static bool wantsIO(int result) {
    return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE;
}

static bool parseIpv4(const char *str, uint8_t out[4]) {
    uint32_t octets[4];
    const char *p = str;
    for (int i = 0; i < 4; ++i) {
        if (*p < '0' || *p > '9')
            return false;
        if (*p == '0' && p[1] >= '0' && p[1] <= '9')
            return false;
        uint32_t val = 0;
        while (*p >= '0' && *p <= '9') {
            val = val * 10u + (uint32_t)(*p - '0');
            if (val > 255u)
                return false;
            ++p;
        }
        octets[i] = val;
        if (i < 3) {
            if (*p != '.')
                return false;
            ++p;
        }
    }
    if (*p != '\0')
        return false;
    for (int i = 0; i < 4; ++i)
        out[i] = (uint8_t)octets[i];
    return true;
}

static bool parseIpv6(const char *str, uint8_t out[16]) {
    uint16_t words[8] = {};
    int count = 0;
    int compressPos = -1;
    const char *p = str;

    if (*p == ':') {
        if (p[1] != ':')
            return false;
        compressPos = 0;
        p += 2;
        if (*p == '\0') {
            memset(out, 0, 16);
            return true;
        }
    }

    while (*p != '\0') {
        if (count >= 8)
            return false;

        const char *segStart = p;
        uint32_t val = 0;
        int digits = 0;
        while ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F')) {
            uint32_t d;
            if (*p >= '0' && *p <= '9')
                d = (uint32_t)(*p - '0');
            else if (*p >= 'a' && *p <= 'f')
                d = (uint32_t)(*p - 'a' + 10);
            else
                d = (uint32_t)(*p - 'A' + 10);
            val = (val << 4) | d;
            if (++digits > 4)
                return false;
            ++p;
        }

        if (*p == '.') {
            if (count > 6)
                return false;
            uint8_t v4[4];
            if (!parseIpv4(segStart, v4))
                return false;
            words[count++] = (uint16_t)(((uint16_t)v4[0] << 8) | v4[1]);
            words[count++] = (uint16_t)(((uint16_t)v4[2] << 8) | v4[3]);
            break;
        }

        if (digits == 0)
            return false;
        words[count++] = (uint16_t)val;

        if (*p == '\0')
            break;
        if (*p != ':')
            return false;
        ++p;
        if (*p == ':') {
            if (compressPos >= 0)
                return false;
            compressPos = count;
            ++p;
            if (*p == '\0')
                break;
        }
        else if (*p == '\0')
            return false;
    }

    if (compressPos >= 0) {
        int zeros = 8 - count;
        if (zeros <= 0)
            return false;
        for (int i = count - 1; i >= compressPos; --i)
            words[i + zeros] = words[i];
        for (int i = 0; i < zeros; ++i)
            words[compressPos + i] = 0;
    }
    else if (count != 8)
        return false;

    for (int i = 0; i < 8; ++i) {
        out[i * 2] = (uint8_t)(words[i] >> 8);
        out[i * 2 + 1] = (uint8_t)(words[i] & 0xFF);
    }
    return true;
}

static size_t parseIpAddress(const char *str, uint8_t out[16]) {
    if (parseIpv4(str, out))
        return 4;
    if (parseIpv6(str, out))
        return 16;
    return 0;
}

static Tls::TlsError ensureCryptoInit(void) {
    LockGuard guard(initLock);
    if (tlsCrypto.initialized)
        return Tls::ERR_OK;

    LockGuard cryptoGuard(cryptoLock);
#if MBEDTLS_VERSION_MAJOR >= 4
    if (psa_crypto_init() != PSA_SUCCESS)
        return Tls::ERR_TLS_INIT;
#else
    mbedtls_entropy_init(&tlsCrypto.entropy);
    mbedtls_ctr_drbg_init(&tlsCrypto.drbg);
    static const unsigned char personalization[] = "flint_tls";
    bool ready = (
#if defined(MBEDTLS_PSA_CRYPTO_C)
        psa_crypto_init() == PSA_SUCCESS &&
#endif
        mbedtls_ctr_drbg_seed(&tlsCrypto.drbg, mbedtls_entropy_func, &tlsCrypto.entropy, personalization, sizeof(personalization) - 1) == 0
    );
    if (!ready) {
        mbedtls_ctr_drbg_free(&tlsCrypto.drbg);
        mbedtls_entropy_free(&tlsCrypto.entropy);
        return Tls::ERR_TLS_INIT;
    }
#endif

    tlsCrypto.initialized = true;
    return Tls::ERR_OK;
}

#if defined(MBEDTLS_X509_TRUSTED_CERTIFICATE_CALLBACK)
static int findTrustedCa(void *ctx, const mbedtls_x509_crt *child, mbedtls_x509_crt **candidates) {
    *candidates = NULL;
    const CaBundle &bundle = *(const CaBundle *)ctx;
    if (bundle.data == NULL || bundle.count == 0)
        return 0;
    const auto &issuer = child->issuer_raw;
    uint32_t first = 0;
    uint32_t last = bundle.count;
    CaBundle::Entry entry;
    while (first < last) {
        uint32_t mid = first + (last - first) / 2;
        if (!bundle.get(mid, entry))
            return MBEDTLS_ERR_X509_INVALID_FORMAT;
        if (entry.compare(issuer.p, issuer.len) < 0)
            first = mid + 1;
        else
            last = mid;
    }
    for (uint32_t i = first; i < bundle.count; ++i) {
        if (!bundle.get(i, entry))
            return MBEDTLS_ERR_X509_INVALID_FORMAT;
        if (entry.compare(issuer.p, issuer.len) != 0)
            break;
        if (*candidates == NULL) {
            *candidates = (mbedtls_x509_crt *)mbedtls_calloc(1, sizeof(mbedtls_x509_crt));
            if (*candidates == NULL)
                return MBEDTLS_ERR_X509_ALLOC_FAILED;
            mbedtls_x509_crt_init(*candidates);
        }
        int result = mbedtls_x509_crt_parse_der(*candidates, entry.der, entry.length);
        if (result != 0) {
            mbedtls_x509_crt_free(*candidates);
            mbedtls_free(*candidates);
            *candidates = NULL;
            return result;
        }
    }
    return 0;
}
#else
static int parseCaBundle(mbedtls_x509_crt *ca, const CaBundle &bundle) {
    uint32_t parsed = 0;
    for (uint32_t i = 0; i < bundle.count; ++i) {
        CaBundle::Entry entry;
        if (!bundle.get(i, entry))
            return -1;
        if (mbedtls_x509_crt_parse_der(ca, entry.der, entry.length) == 0)
            ++parsed;
    }
    return parsed > 0 ? 0 : -1;
}
#endif

static bool getSocketAddress(Net::SockAddrInfo entry, uint16_t port, Net::SockAddr *address) {
    *address = {};
    address->port = port;
    switch (Net::getAddrFamily(entry)) {
        case Net::NET_INET4: {
            uint32_t ip = Net::getIPv4Addr(entry);
            address->addr[10] = 0xFF;
            address->addr[11] = 0xFF;
            address->addr[12] = (uint8_t)(ip >> 24);
            address->addr[13] = (uint8_t)(ip >> 16);
            address->addr[14] = (uint8_t)(ip >> 8);
            address->addr[15] = (uint8_t)ip;
            return true;
        }
        case Net::NET_INET6:
            Net::getIPv6Addr(entry, address->addr, &address->scopeId);
            return true;
        default:
            return false;
    }
}

static Tls::TlsError checkDeadline(int64_t deadline) {
    if (System::getTimeMillis() >= deadline)
        return Tls::ERR_TIMEOUT;
    return Tls::ERR_OK;
}

static Tls::TlsError connectSocket(TlsSocketImpl *socket, const char *host, uint16_t port, int64_t deadline) {
    char service[6];
    snprintf(service, sizeof(service), "%u", (unsigned)port);

    Net::SockAddrInfo addresses = Net::getAddrInfo(host, service);
    Tls::TlsError result = checkDeadline(deadline);
    if (result == Tls::ERR_OK && addresses == NULL)
        return Tls::ERR_DNS;

    for (Net::SockAddrInfo entry = addresses; entry != NULL && result == Tls::ERR_OK;
         entry = Net::nextAddrInfo(entry)) {
        Net::SockAddr address;
        if (!getSocketAddress(entry, port, &address))
            continue;

        Net::SockHandle sock = Net::socket(true);
        if (sock == NULL)
            continue;

        Net::SockError status = Net::connect(sock, &address);
        while (status == Net::SOCK_INPROGRESS && result == Tls::ERR_OK) {
            bool connected = false;
            if (Net::isConnected(sock, &connected) != Net::SOCK_OK)
                status = Net::SOCK_ERR;
            else if (connected)
                status = Net::SOCK_OK;
            else
                Thread::sleep(POLL_MS);
            result = checkDeadline(deadline);
        }

        if (status == Net::SOCK_OK && result == Tls::ERR_OK) {
            socket->sock = sock;
            break;
        }
        Net::close(sock);
        result = checkDeadline(deadline);
    }

    if (addresses != NULL)
        Net::freeAddrInfo(addresses);
    if (result == Tls::ERR_OK && socket->sock == NULL)
        return Tls::ERR_CONNECT;
    return result;
}

static int bioSend(void *arg, const unsigned char *buf, size_t len) {
    TlsSocketImpl *socket = (TlsSocketImpl *)arg;
    int32_t sent = 0;
    Net::SockError status = Net::send(socket->sock, (uint8_t *)buf, (uint32_t)len, &sent);
    if (status == Net::SOCK_OK && sent > 0)
        return sent;
    if (status == Net::SOCK_ERR || status == Net::SOCK_CLOSED)
        return MBEDTLS_ERR_NET_SEND_FAILED;
    return MBEDTLS_ERR_SSL_WANT_WRITE;
}

static int bioRecv(void *arg, unsigned char *buf, size_t len) {
    TlsSocketImpl *socket = (TlsSocketImpl *)arg;
    int32_t received = 0;
    Net::SockError status = Net::recv(socket->sock, buf, (uint32_t)len, &received);
    if (status == Net::SOCK_OK && received > 0)
        return received;
    if (status == Net::SOCK_CLOSED)
        return 0;
    if (status == Net::SOCK_ERR)
        return MBEDTLS_ERR_NET_RECV_FAILED;
    return MBEDTLS_ERR_SSL_WANT_READ;
}

static bool preparePeer(const char *host, TlsPeerIp *ip, char *dnsName) {
    size_t len = strlen(host);
    if (len == 0 || len > FLINT_TLS_MAX_HOST_LEN)
        return false;

    bool absolute = host[len - 1] == '.';
    if (absolute)
        --len;
    if (len == 0 || len >= FLINT_TLS_MAX_HOST_LEN)
        return false;

    memcpy(dnsName, host, len);
    dnsName[len] = '\0';
    ip->len = parseIpAddress(dnsName, ip->bytes);
    if (ip->len != 0)
        return !absolute;

    size_t labelLen = 0;
    for (size_t i = 0; i < len; ++i) {
        char c = dnsName[i];
        if (c == '.') {
            if (labelLen == 0 || dnsName[i - 1] == '-')
                return false;
            labelLen = 0;
            continue;
        }
        bool alphaNumeric = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (!alphaNumeric && (c != '-' || labelLen == 0))
            return false;
        if (++labelLen > 63)
            return false;
    }
    return labelLen != 0 && dnsName[len - 1] != '-';
}

static int verifyPeerName(void *arg, mbedtls_x509_crt *cert, int depth, uint32_t *flags) {
    if (depth != 0 || *flags != 0)
        return 0;

    const TlsPeerIp *ip = (const TlsPeerIp *)arg;
    bool isIp = ip->len != 0;
    int tag = MBEDTLS_ASN1_CONTEXT_SPECIFIC |
              (isIp ? MBEDTLS_X509_SAN_IP_ADDRESS : MBEDTLS_X509_SAN_DNS_NAME);

    for (const mbedtls_x509_sequence *entry = &cert->subject_alt_names; entry != NULL; entry = entry->next) {
        if (entry->buf.tag != tag || entry->buf.p == NULL)
            continue;
        if (!isIp || (entry->buf.len == ip->len && memcmp(entry->buf.p, ip->bytes, ip->len) == 0))
            return 0;
    }

    *flags |= MBEDTLS_X509_BADCERT_CN_MISMATCH;
    return 0;
}

static Tls::TlsError handshake(TlsSocketImpl *socket, int64_t deadline) {
    for (;;) {
        Tls::TlsError status = checkDeadline(deadline);
        if (status != Tls::ERR_OK)
            return status;

        cryptoLock.lock();
        int result = mbedtls_ssl_handshake(&socket->ssl);
        cryptoLock.unlock();

        if (result == 0)
            return Tls::ERR_OK;
        if (result == MBEDTLS_ERR_SSL_TIMEOUT)
            return Tls::ERR_TIMEOUT;
        if (result == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED)
            return Tls::ERR_CERT_VERIFY;
        if (result == MBEDTLS_ERR_SSL_ALLOC_FAILED)
            return Tls::ERR_NO_MEM;
        if (!wantsIO(result))
            return Tls::ERR_HANDSHAKE;

        Thread::sleep(POLL_MS);
    }
}

static void copyString(char *dst, size_t size, const char *src) {
    if (size == 0)
        return;
    size_t n = (src != NULL) ? strlen(src) : 0u;
    if (n >= size)
        n = size - 1u;
    if (n > 0)
        memcpy(dst, src, n);
    dst[n] = '\0';
}

static void cipherToIana(char *dst, size_t size, const char *src) {
    if (src == NULL) {
        copyString(dst, size, "");
        return;
    }
    if (strncmp(src, "TLS1-3-", 7) == 0) {
        copyString(dst, size, "TLS_");
        size_t used = strlen(dst);
        copyString(dst + used, size - used, src + 7);
    }
    else
        copyString(dst, size, src);
    for (char *p = dst; *p != '\0'; p++) {
        if (*p == '-')
            *p = '_';
    }
}

static void reverseDn(char *dst, size_t size, const char *src) {
    size_t end = strlen(src);
    size_t out = 0;
    while (end > 0 && out + 1u < size) {
        size_t begin = 0;
        for (size_t i = end; i >= 2; i--) {
            if (src[i - 2] == ',' && src[i - 1] == ' ' && (i < 3 || src[i - 3] != '\\')) {
                begin = i;
                break;
            }
        }
        if (out > 0) {
            if (out + 3u > size)
                break;
            dst[out++] = ',';
            dst[out++] = ' ';
        }
        size_t part = end - begin;
        if (out + part >= size)
            part = size - 1u - out;
        memcpy(dst + out, src + begin, part);
        out += part;
        end = (begin >= 2) ? begin - 2u : 0u;
    }
    dst[out] = '\0';
}

static void signatureAlgorithmName(char *dst, size_t size, const mbedtls_x509_crt *crt) {
    struct SigAlgEntry {
        const char *oid;
        size_t oidLen;
        const char *name;
    };
    static const SigAlgEntry table[] = {
        { MBEDTLS_OID_PKCS1_MD5,    sizeof(MBEDTLS_OID_PKCS1_MD5) - 1,    "MD5withRSA" },
        { MBEDTLS_OID_PKCS1_SHA1,   sizeof(MBEDTLS_OID_PKCS1_SHA1) - 1,   "SHA1withRSA" },
        { MBEDTLS_OID_PKCS1_SHA224, sizeof(MBEDTLS_OID_PKCS1_SHA224) - 1, "SHA224withRSA" },
        { MBEDTLS_OID_PKCS1_SHA256, sizeof(MBEDTLS_OID_PKCS1_SHA256) - 1, "SHA256withRSA" },
        { MBEDTLS_OID_PKCS1_SHA384, sizeof(MBEDTLS_OID_PKCS1_SHA384) - 1, "SHA384withRSA" },
        { MBEDTLS_OID_PKCS1_SHA512, sizeof(MBEDTLS_OID_PKCS1_SHA512) - 1, "SHA512withRSA" },
        { MBEDTLS_OID_RSASSA_PSS,   sizeof(MBEDTLS_OID_RSASSA_PSS) - 1,   "RSASSA-PSS" },
        { MBEDTLS_OID_ECDSA_SHA1,   sizeof(MBEDTLS_OID_ECDSA_SHA1) - 1,   "SHA1withECDSA" },
        { MBEDTLS_OID_ECDSA_SHA224, sizeof(MBEDTLS_OID_ECDSA_SHA224) - 1, "SHA224withECDSA" },
        { MBEDTLS_OID_ECDSA_SHA256, sizeof(MBEDTLS_OID_ECDSA_SHA256) - 1, "SHA256withECDSA" },
        { MBEDTLS_OID_ECDSA_SHA384, sizeof(MBEDTLS_OID_ECDSA_SHA384) - 1, "SHA384withECDSA" },
        { MBEDTLS_OID_ECDSA_SHA512, sizeof(MBEDTLS_OID_ECDSA_SHA512) - 1, "SHA512withECDSA" },
    };

    dst[0] = '\0';
    for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); ++i) {
        if (crt->sig_oid.len == table[i].oidLen &&
            memcmp(crt->sig_oid.p, table[i].oid, table[i].oidLen) == 0) {
            copyString(dst, size, table[i].name);
            return;
        }
    }
    if (mbedtls_oid_get_numeric_string(dst, size, &crt->sig_oid) < 0)
        dst[0] = '\0';
}

static int64_t x509TimeToMillis(const mbedtls_x509_time *tm) {
    int y = tm->year - (tm->mon <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int mp = (tm->mon + 9) % 12;
    int doy = (153 * mp + 2) / 5 + tm->day - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    int64_t days = (int64_t)era * 146097 + doe - 719468;
    int64_t secs = days * 86400 + (int64_t)tm->hour * 3600 + tm->min * 60 + tm->sec;
    return secs * 1000;
}

#if defined(MBEDTLS_PLATFORM_MS_TIME_ALT)
extern "C" mbedtls_ms_time_t mbedtls_ms_time(void) {
    return (mbedtls_ms_time_t)System::getTimeMillis();
}
#endif

#if defined(MBEDTLS_ENTROPY_HARDWARE_ALT) && (MBEDTLS_VERSION_MAJOR < 4)
extern "C" int mbedtls_hardware_poll(void *, unsigned char *output, size_t len, size_t *olen) {
    if (len > UINT32_MAX) {
        *olen = 0;
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    }
    for (size_t i = 0; i < len; i++)
        output[i] = (uint8_t)(System::rand() >> 7);
    *olen = len;
    return 0;
}
#endif

Tls::TlsHandle FlintAPI::TlsSocket::open(const char *host, uint16_t port, uint32_t timeout, const uint8_t *ca, uint32_t caLen, Tls::TlsError *error) {
    auto setError = [&](Tls::TlsError err) {
        if (error != NULL)
            *error = err;
    };

    setError(Tls::ERR_OK);
    if (host == NULL || port == 0) {
        setError(Tls::ERR_INVALID_HOST);
        return NULL;
    }

    CaBundle bundle = {ca, caLen, 0};
    if (!bundle.valid()) {
        setError(Tls::ERR_TLS_INIT);
        return NULL;
    }

    int64_t deadline = timeout == 0 ? INT64_MAX : System::getTimeMillis() + timeout;
    TlsPeerIp ip = {};
    char dnsName[FLINT_TLS_MAX_HOST_LEN];
    if (!preparePeer(host, &ip, dnsName)) {
        setError(Tls::ERR_INVALID_HOST);
        return NULL;
    }

    Tls::TlsError initStatus = ensureCryptoInit();
    if (initStatus != Tls::ERR_OK) {
        setError(initStatus);
        return NULL;
    }

    void *mem = System::malloc(sizeof(TlsSocketImpl));
    if (mem == NULL) {
        setError(Tls::ERR_NO_MEM);
        return NULL;
    }
    TlsSocketImpl *socket = new (mem) TlsSocketImpl();
    socket->peerIp = ip;

    cryptoLock.lock();
    mbedtls_ssl_init(&socket->ssl);
    mbedtls_ssl_config_init(&socket->config);
#if defined(MBEDTLS_X509_TRUSTED_CERTIFICATE_CALLBACK)
    socket->ca = bundle;
    int result = 0;
#else
    mbedtls_x509_crt_init(&socket->ca);
    int result = parseCaBundle(&socket->ca, bundle);
#endif
    if (result == 0)
        result = mbedtls_ssl_config_defaults(&socket->config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
    if (result == 0) {
        mbedtls_ssl_conf_authmode(&socket->config, MBEDTLS_SSL_VERIFY_REQUIRED);
#if defined(MBEDTLS_X509_TRUSTED_CERTIFICATE_CALLBACK)
        mbedtls_ssl_conf_ca_cb(&socket->config, findTrustedCa, &socket->ca);
#else
        mbedtls_ssl_conf_ca_chain(&socket->config, &socket->ca, NULL);
#endif
#if MBEDTLS_VERSION_MAJOR < 4
        mbedtls_ssl_conf_rng(&socket->config, mbedtls_ctr_drbg_random, &tlsCrypto.drbg);
#endif
        result = mbedtls_ssl_setup(&socket->ssl, &socket->config);
    }
    if (result == 0) {
        mbedtls_ssl_set_verify(&socket->ssl, verifyPeerName, &socket->peerIp);
        result = mbedtls_ssl_set_hostname(&socket->ssl, ip.len != 0 ? NULL : dnsName);
    }
    if (result == 0)
        mbedtls_ssl_set_bio(&socket->ssl, socket, bioSend, bioRecv, NULL);
    cryptoLock.unlock();

    if (result == 0) {
        Tls::TlsError status = checkDeadline(deadline);
        if (status == Tls::ERR_OK)
            status = connectSocket(socket, host, port, deadline);
        if (status == Tls::ERR_OK)
            status = handshake(socket, deadline);
        if (status == Tls::ERR_OK) {
#if defined(MBEDTLS_X509_TRUSTED_CERTIFICATE_CALLBACK)
            socket->ca = {};
#endif
            socket->handshaken = true;
            return (Tls::TlsHandle)socket;
        }
        setError(status);
    }
    else
        setError(result == MBEDTLS_ERR_SSL_ALLOC_FAILED ? Tls::ERR_NO_MEM : Tls::ERR_TLS_INIT);

    FlintAPI::TlsSocket::close((Tls::TlsHandle)socket, false);
    return NULL;
}

int32_t FlintAPI::TlsSocket::read(Tls::TlsHandle socket, uint8_t *buf, uint32_t len) {
    if (socket == NULL)
        return Tls::ERR_CONN_CLOSED;
    if (len == 0)
        return 0;
    if (buf == NULL)
        return Tls::ERR_RECV;

    TlsSocketImpl *s = (TlsSocketImpl *)socket;
    LockGuard guard(s->lock);
    if (s->closed)
        return Tls::ERR_CONN_CLOSED;

    LockGuard cryptoGuard(cryptoLock);
    int result;
    do {
        result = mbedtls_ssl_read(&s->ssl, buf, len);
#ifdef MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
    } while (result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET);
#else
    } while (false);
#endif

    if (result > 0)
        return result;
    if (wantsIO(result))
        return 0;

    s->closed = true;
    if (result == 0 || result == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || result == MBEDTLS_ERR_SSL_CONN_EOF)
        return Tls::ERR_CONN_CLOSED;
    s->handshaken = false;
    return Tls::ERR_RECV;
}

Tls::TlsError FlintAPI::TlsSocket::write(Tls::TlsHandle socket, const uint8_t *buf, uint32_t len) {
    if (socket == NULL)
        return Tls::ERR_CONN_CLOSED;
    if (len == 0)
        return Tls::ERR_OK;
    if (buf == NULL)
        return Tls::ERR_SEND;

    TlsSocketImpl *s = (TlsSocketImpl *)socket;
    LockGuard guard(s->lock);
    if (s->closed)
        return Tls::ERR_CONN_CLOSED;

    int64_t deadline = System::getTimeMillis() + IO_TIMEOUT_MS;
    Tls::TlsError status = Tls::ERR_SEND;
    while (len > 0) {
        if (System::getTimeMillis() >= deadline) {
            status = Tls::ERR_TIMEOUT;
            break;
        }
        cryptoLock.lock();
        int result = mbedtls_ssl_write(&s->ssl, buf, len);
        cryptoLock.unlock();
        if (result > 0) {
            buf += result;
            len -= (uint32_t)result;
            deadline = System::getTimeMillis() + IO_TIMEOUT_MS;
        }
        else if (wantsIO(result))
            Thread::sleep(POLL_MS);
        else
            break;
    }

    if (len == 0)
        return Tls::ERR_OK;
    s->closed = true;
    s->handshaken = false;
    return status;
}

void FlintAPI::TlsSocket::getSessionInfo(Tls::TlsHandle socket, Tls::TlsSessionInfo *info) {
    if (info == NULL)
        return;
    *info = {};
    if (socket == NULL)
        return;

    TlsSocketImpl *s = (TlsSocketImpl *)socket;
    LockGuard guard(s->lock);
    LockGuard cryptoGuard(cryptoLock);

    copyString(info->protocol, sizeof(info->protocol), mbedtls_ssl_get_version(&s->ssl));
    cipherToIana(info->cipherSuite, sizeof(info->cipherSuite), mbedtls_ssl_get_ciphersuite(&s->ssl));

    const mbedtls_x509_crt *crt = mbedtls_ssl_get_peer_cert(&s->ssl);
    if (crt != NULL) {
        char dn[256];
        if (mbedtls_x509_dn_gets(dn, sizeof(dn), &crt->subject) >= 0)
            reverseDn(info->subject, sizeof(info->subject), dn);
        if (mbedtls_x509_dn_gets(dn, sizeof(dn), &crt->issuer) >= 0)
            reverseDn(info->issuer, sizeof(info->issuer), dn);
        info->certVersion = crt->version;
        signatureAlgorithmName(info->sigAlg, sizeof(info->sigAlg), crt);
        if (mbedtls_x509_serial_gets(info->serial, sizeof(info->serial), &crt->serial) < 0)
            info->serial[0] = '\0';
        info->notBeforeMs = x509TimeToMillis(&crt->valid_from);
        info->notAfterMs = x509TimeToMillis(&crt->valid_to);
    }
}

void FlintAPI::TlsSocket::close(Tls::TlsHandle socket, bool notifyPeer) {
    if (socket == NULL)
        return;

    TlsSocketImpl *s = (TlsSocketImpl *)socket;
    if (s->handshaken && notifyPeer) {
        uint32_t timeout = IO_TIMEOUT_MS < CLOSE_TIMEOUT_MS ? IO_TIMEOUT_MS : CLOSE_TIMEOUT_MS;
        int64_t deadline = System::getTimeMillis() + timeout;
        do {
            cryptoLock.lock();
            int result = mbedtls_ssl_close_notify(&s->ssl);
            cryptoLock.unlock();
            if (!wantsIO(result))
                break;
            Thread::sleep(POLL_MS);
        } while (System::getTimeMillis() < deadline);
    }
    if (s->sock != NULL)
        Net::close(s->sock);

    cryptoLock.lock();
    mbedtls_ssl_free(&s->ssl);
    mbedtls_ssl_config_free(&s->config);
#if !defined(MBEDTLS_X509_TRUSTED_CERTIFICATE_CALLBACK)
    mbedtls_x509_crt_free(&s->ca);
#endif
    cryptoLock.unlock();

    s->~TlsSocketImpl();
    System::free(s);
}

#endif /* FLINT_API_NET_ENABLED */
