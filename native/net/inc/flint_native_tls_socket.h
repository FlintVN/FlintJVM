#ifndef __FLINT_NATIVE_TLS_SOCKET_H
#define __FLINT_NATIVE_TLS_SOCKET_H

#include "flint_native.h"
#include "flint_default_conf.h"

#if FLINT_API_NET_ENABLED

#ifndef FLINT_TLS_DEFAULT_OPEN_TIMEOUT_MS
#define FLINT_TLS_DEFAULT_OPEN_TIMEOUT_MS   30000u
#endif

jlong NativeTlsSocket_Open(FNIEnv *env, jstring host, jint port, jbyteArray caBundle, jint timeout);
jint NativeTlsSocket_Read(FNIEnv *env, jobject tlsObj, jbyteArray b, jint off, jint len);
jvoid NativeTlsSocket_Write(FNIEnv *env, jobject tlsObj, jbyteArray b, jint off, jint len);
jobjectArray NativeTlsSocket_GetSessionInfo(FNIEnv *env, jobject tlsObj);
jvoid NativeTlsSocket_Close(FNIEnv *env, jobject tlsObj);

inline constexpr NativeMethod tlsSocketMethods[] = {
    NATIVE_METHOD("open",           "(Ljava/lang/String;I[BI)J", NativeTlsSocket_Open),
    NATIVE_METHOD("read",           "([BII)I",                   NativeTlsSocket_Read),
    NATIVE_METHOD("write",          "([BII)V",                   NativeTlsSocket_Write),
    NATIVE_METHOD("getSessionInfo", "()[Ljava/lang/String;",     NativeTlsSocket_GetSessionInfo),
    NATIVE_METHOD("close",          "()V",                       NativeTlsSocket_Close),
};

#endif /* FLINT_API_NET_ENABLED */

#endif /* __FLINT_NATIVE_TLS_SOCKET_H */
