
#ifndef __FLINT_NATIVE_ARRAYS_SUPPORT_H
#define __FLINT_NATIVE_ARRAYS_SUPPORT_H

#include "flint_native.h"

jint NativeArraysSupport_MismatchBool(FNIEnv *env, jboolArray a, jboolArray b, jint length);
jint NativeArraysSupport_MismatchBoolRange(FNIEnv *env, jboolArray a, jint aFromIndex, jboolArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchByte(FNIEnv *env, jbyteArray a, jbyteArray b, jint length);
jint NativeArraysSupport_MismatchByteRange(FNIEnv *env, jbyteArray a, jint aFromIndex, jbyteArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchChar(FNIEnv *env, jcharArray a, jcharArray b, jint length);
jint NativeArraysSupport_MismatchCharRange(FNIEnv *env, jcharArray a, jint aFromIndex, jcharArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchShort(FNIEnv *env, jshortArray a, jshortArray b, jint length);
jint NativeArraysSupport_MismatchShortRange(FNIEnv *env, jshortArray a, jint aFromIndex, jshortArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchInt(FNIEnv *env, jintArray a, jintArray b, jint length);
jint NativeArraysSupport_MismatchIntRange(FNIEnv *env, jintArray a, jint aFromIndex, jintArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchFloat(FNIEnv *env, jfloatArray a, jfloatArray b, jint length);
jint NativeArraysSupport_MismatchFloatRange(FNIEnv *env, jfloatArray a, jint aFromIndex, jfloatArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchLong(FNIEnv *env, jlongArray a, jlongArray b, jint length);
jint NativeArraysSupport_MismatchLongRange(FNIEnv *env, jlongArray a, jint aFromIndex, jlongArray b, jint bFromIndex, jint length);
jint NativeArraysSupport_MismatchDouble(FNIEnv *env, jdoubleArray a, jdoubleArray b, jint length);
jint NativeArraysSupport_MismatchDoubleRange(FNIEnv *env, jdoubleArray a, jint aFromIndex, jdoubleArray b, jint bFromIndex, jint length);

inline constexpr NativeMethod arraysSupportMethods[] = {
    NATIVE_METHOD("mismatch", "([Z[ZI)I",   NativeArraysSupport_MismatchBool),
    NATIVE_METHOD("mismatch", "([ZI[ZII)I", NativeArraysSupport_MismatchBoolRange),
    NATIVE_METHOD("mismatch", "([B[BI)I",   NativeArraysSupport_MismatchByte),
    NATIVE_METHOD("mismatch", "([BI[BII)I", NativeArraysSupport_MismatchByteRange),
    NATIVE_METHOD("mismatch", "([C[CI)I",   NativeArraysSupport_MismatchChar),
    NATIVE_METHOD("mismatch", "([CI[CII)I", NativeArraysSupport_MismatchCharRange),
    NATIVE_METHOD("mismatch", "([S[SI)I",   NativeArraysSupport_MismatchShort),
    NATIVE_METHOD("mismatch", "([SI[SII)I", NativeArraysSupport_MismatchShortRange),
    NATIVE_METHOD("mismatch", "([I[II)I",   NativeArraysSupport_MismatchInt),
    NATIVE_METHOD("mismatch", "([II[III)I", NativeArraysSupport_MismatchIntRange),
    NATIVE_METHOD("mismatch", "([F[FI)I",   NativeArraysSupport_MismatchFloat),
    NATIVE_METHOD("mismatch", "([FI[FII)I", NativeArraysSupport_MismatchFloatRange),
    NATIVE_METHOD("mismatch", "([J[JI)I",   NativeArraysSupport_MismatchLong),
    NATIVE_METHOD("mismatch", "([JI[JII)I", NativeArraysSupport_MismatchLongRange),
    NATIVE_METHOD("mismatch", "([D[DI)I",   NativeArraysSupport_MismatchDouble),
    NATIVE_METHOD("mismatch", "([DI[DII)I", NativeArraysSupport_MismatchDoubleRange),
};

#endif /* __FLINT_NATIVE_ARRAYS_SUPPORT_H */
