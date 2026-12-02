
#ifndef __FLINT_NATIVE_INFLATER_H
#define __FLINT_NATIVE_INFLATER_H

#include "flint_native.h"

jlong NativeInflater_Init(FNIEnv *env, jbool nowrap);
jvoid NativeInflater_SetDictionary(FNIEnv *env, jlong addr, jbyteArray b, jint off, jint len);
jint NativeInflater_InflateBytes(FNIEnv *env, jobject obj, jlong addr, jbyteArray b, jint off, jint len);
jint NativeInflater_GetAdler(FNIEnv *env, jlong addr);
jvoid NativeInflater_Reset(FNIEnv *env, jlong addr);
jvoid NativeInflater_End(FNIEnv *env, jlong addr);

inline constexpr NativeMethod inflaterMethods[] = {
    NATIVE_METHOD("init",          "(Z)J",     NativeInflater_Init),
    NATIVE_METHOD("setDictionary", "(J[BII)V", NativeInflater_SetDictionary),
    NATIVE_METHOD("inflateBytes",  "(J[BII)I", NativeInflater_InflateBytes),
    NATIVE_METHOD("getAdler",      "(J)I",     NativeInflater_GetAdler),
    NATIVE_METHOD("reset",         "(J)V",     NativeInflater_Reset),
    NATIVE_METHOD("end",           "(J)V",     NativeInflater_End),
};

#endif /* __FLINT_NATIVE_INFLATER_H */
