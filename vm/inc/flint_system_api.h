
#ifndef __FLINT_SYSTEM_API_H
#define __FLINT_SYSTEM_API_H

#include <stdint.h>
#include "flint_native.h"
#include "flint_default_conf.h"

class FExec;
class FileReader;

namespace FlintAPI::System {
    void reset(void);
    uint32_t rand(void);
    void *malloc(uint32_t size);
    void *realloc(void *p, uint32_t size);
    void free(void *p);
    uint32_t freeMemory(void);
    uint32_t totalMemory(void);
    void consoleWrite(uint8_t *utf8, uint32_t length);
    int64_t getTimeNanos(void);
    int64_t getTimeMillis(void);
    const char *getClassPath(uint32_t index);
    JNMPtr findNativeMethod(MethodInfo *methodInfo);
};

namespace FlintAPI::IO {
    typedef void * FileHandle;
    typedef void * DirHandle;

    typedef enum : uint8_t {
        FILE_MODE_OPEN_EXISTING = 0x00, /* Opens the file. The function fails if the file is not existing. */
        FILE_MODE_READ = 0x01,          /* Specifies read access to the file. Data can be read from the file. */
        FILE_MODE_WRITE = 0x02,         /* Specifies write access to the file. Data can be written to the file. Combine with FA_READ for read-write access. */
        FILE_MODE_CREATE_NEW = 0x04,    /* Creates a new file. The function fails if the file is existing. */
        FILE_MODE_CREATE_ALWAYS = 0x08, /* Creates a new file. If the file is existing, the file is truncated and overwritten. */
        FILE_MODE_OPEN_ALWAYS = 0x10,   /* Opens the file. If it is not exist, a new file is created. */
        FILE_MODE_APPEND = 0x30         /* Same as FA_OPEN_ALWAYS except the read/write pointer is set end of the file. */
    } FileMode;

    typedef enum : uint8_t {
        FILE_RESULT_OK = 0,
        FILE_RESULT_ERR,
        FILE_RESULT_NO_PATH,
        FILE_RESULT_DENIED,
        FILE_RESULT_EXIST,
        FILE_RESULT_WRITE_PROTECTED,
        FILE_RESULT_BUSY,
        FILE_RESULT_TOO_MANY_OPEN_FILES,
    } FileResult;

    typedef struct {
        union {
            uint8_t attribute;
            struct {
                uint8_t readOnly : 1;
                uint8_t hidden : 1;
                uint8_t system : 1;
                uint8_t archive : 1;
                uint8_t directory : 1;
            };
        };
        char name[FILE_NAME_BUFF_SIZE];
        uint32_t size;
        uint64_t time;
    } FileInfo;

    FileResult finfo(const char *fileName, FileInfo *fileInfo);
    FileHandle fopen(const char *fileName, FileMode mode);
    FileResult fread(FileHandle handle, void *buff, uint32_t btr, uint32_t *br);
    FileResult fwrite(FileHandle handle, void *buff, uint32_t btw, uint32_t *bw);
    uint32_t fsize(FileHandle handle);
    uint32_t ftell(FileHandle handle);
    FileResult fseek(FileHandle handle, uint32_t offset);
    FileResult fsync(FileHandle handle);
    FileResult ftruncate(FileHandle handle, uint32_t length);
    FileResult fclose(FileHandle handle);
    FileResult fremove(const char *fileName);
    FileResult frename(const char *oldName, const char *newName);

    DirHandle opendir(const char *dirName);
    FileResult readdir(DirHandle handle, FileInfo *fileInfo);
    FileResult closedir(DirHandle handle);
    FileResult mkdir(const char *path);
};

namespace FlintAPI::Thread {
    typedef void * ThreadHandle;

    typedef enum : uint8_t {
        THREAD_PRIORITY_LOW,
        THREAD_PRIORITY_MEDIUM,
        THREAD_PRIORITY_HIGH
    } ThreadPriority;

    typedef enum : uint32_t {
        THREAD_NOTIFY_INTERRUPT,
        THREAD_NOTIFY_TERMINATE,
        THREAD_NOTIFY_OBJECT_NOTIFY,
        THREAD_NOTIFY_SYSTEM_EVENT,
        THREAD_NOTIFY_TIMEOUT = 0xFFFFFFFF,
    } ThreadNotify;

    ThreadHandle create(void (*task)(void *), void *param, uint32_t stackSize = 0, ThreadPriority priority = THREAD_PRIORITY_LOW);
    ThreadHandle getCurrentThread(void);
    void terminate(ThreadHandle handle);
    void sleep(uint32_t ms);
    void yield(void);
    ThreadNotify wait(uint32_t ms);
    void notify(ThreadHandle handle, ThreadNotify notifyValue);
};

#ifdef FLINT_API_NET_ENABLED
namespace FlintAPI::Socket {
    typedef void * SockHandle;
    typedef void * SockAddrInfo;

    typedef enum {
        NET_UNSPEC = 0,
        NET_INET4 = 1,
        NET_INET6 = 2
    } AddrFamily;

    typedef struct {
        uint8_t addr[16];
        uint16_t port;
        uint32_t scopeId;
    } SockAddr;

    typedef enum {
        SOCK_TCP_NODELAY,
        SOCK_SO_LINGER,
        SOCK_SO_REUSEADDR,
        SOCK_UNICAST_HOPS,
        SOCK_JOIN_GROUP,
        SOCK_LEAVE_GROUP,
        SOCK_SO_BINDADDR,
    } SockOpt;

    typedef enum {
        SOCK_OK,
        SOCK_CLOSED,
        SOCK_TIMEOUT,
        SOCK_PENDING,
        SOCK_INPROGRESS,
        SOCK_ERR,
    } SockError;

    const char *getLocalHostName(void);

    SockAddrInfo getAddrInfo(const char *hostname, const char *servname);
    SockAddrInfo nextAddrInfo(SockAddrInfo addrInfo);
    AddrFamily getAddrFamily(SockAddrInfo addrInfo);
    uint32_t getIPv4Addr(SockAddrInfo addrInfo);
    void getIPv6Addr(SockAddrInfo addrInfo, uint8_t *ip6, uint32_t *scopeId);
    void freeAddrInfo(SockAddrInfo addrInfo);

    SockHandle socket(bool stream);
    SockError connect(SockHandle sock, SockAddr *addr);
    SockError isConnected(SockHandle sock, bool *connected);
    SockError bind(SockHandle sock, SockAddr *addr);
    SockError listen(SockHandle sock, int32_t count);
    SockError accept(SockHandle server, SockAddr *addr, SockHandle *client);
    SockError send(SockHandle sock, uint8_t *data, uint32_t len, int32_t *sent);
    SockError sendTo(SockHandle sock, SockAddr *addr, uint8_t *data, uint32_t len, int32_t *sent);
    SockError recv(SockHandle sock, uint8_t *buf, uint32_t len, int32_t *read);
    SockError recvFrom(SockHandle sock, SockAddr *addr, uint8_t *buf, uint32_t len, int32_t *read);
    int32_t available(SockHandle sock);

    SockError getSockOpt(SockHandle sock, SockOpt opt, bool *on, void *value);
    SockError setSockOpt(SockHandle sock, SockOpt opt, bool on, void *value);

    void close(SockHandle sock);
};

namespace FlintAPI::TlsSocket {
    typedef void * TlsHandle;

    enum TlsError {
        ERR_OK = 0,
        ERR_NO_MEM = -1,
        ERR_DNS = -2,
        ERR_CONNECT = -3,
        ERR_TLS_INIT = -4,
        ERR_HANDSHAKE = -5,
        ERR_CERT_VERIFY = -6,
        ERR_SEND = -7,
        ERR_RECV = -8,
        ERR_TIMEOUT = -9,
        ERR_CONN_CLOSED = -10,
        ERR_ABORTED = -11,
        ERR_INVALID_HOST = -12,
    };

    struct TlsSessionInfo {
        char protocol[16];
        char cipherSuite[64];
        char subject[256];
        char issuer[256];
        int certVersion;
        char sigAlg[48];
        char serial[96];
        int64_t notBeforeMs;
        int64_t notAfterMs;
    };

    TlsHandle open(const char *host, uint16_t port, uint32_t timeout, const uint8_t *ca, uint32_t caLen, TlsError *error = NULL);
    int32_t read(TlsHandle socket, uint8_t *buf, uint32_t len);
    TlsError write(TlsHandle socket, const uint8_t *buf, uint32_t len);
    void getSessionInfo(TlsHandle socket, TlsSessionInfo *info);
    void close(TlsHandle socket, bool notifyPeer = true);
};
#endif /* FLINT_API_NET_ENABLED */

#endif /* __FLINT_SYSTEM_API_H */
