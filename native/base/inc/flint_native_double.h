
#ifndef __FLINT_NATIVE_DOUBLE_H
#define __FLINT_NATIVE_DOUBLE_H

#include "flint_native.h"

jbool NativeDouble_IsNaN(FNIEnv *env, jdouble v);
jbool NativeDouble_IsInfinite(FNIEnv *env, jdouble v);
jbool NativeDouble_IsFinite(FNIEnv *env, jdouble d);
jint NativeDouble_HashCode(FNIEnv *env, jdouble value);
jlong NativeDouble_DoubleToLongBits(FNIEnv *env, jdouble value);
jlong NativeDouble_DoubleToRawLongBits(FNIEnv *env, jdouble value);
jdouble NativeDouble_LongBitsToDouble(FNIEnv *env, jlong bits);
jint NativeDouble_Compare(FNIEnv *env, jdouble d1, jdouble d2);
jdouble NativeDouble_Sum(FNIEnv *env, jdouble a, jdouble b);
jdouble NativeDouble_Max(FNIEnv *env, jdouble a, jdouble b);
jdouble NativeDouble_Min(FNIEnv *env, jdouble a, jdouble b);

inline constexpr NativeMethod doubleMethods[] = {
    NATIVE_METHOD("isNaN",               "(D)Z",  NativeDouble_IsNaN),
    NATIVE_METHOD("isInfinite",          "(D)Z",  NativeDouble_IsInfinite),
    NATIVE_METHOD("isFinite",            "(D)Z",  NativeDouble_IsFinite),
    NATIVE_METHOD("hashCode",            "(D)I",  NativeDouble_HashCode),
    NATIVE_METHOD("doubleToLongBits",    "(D)J",  NativeDouble_DoubleToLongBits),
    NATIVE_METHOD("doubleToRawLongBits", "(D)J",  NativeDouble_DoubleToRawLongBits),
    NATIVE_METHOD("longBitsToDouble",    "(J)D",  NativeDouble_LongBitsToDouble),
    NATIVE_METHOD("compare",             "(DD)I", NativeDouble_Compare),
    NATIVE_METHOD("sum",                 "(DD)D", NativeDouble_Sum),
    NATIVE_METHOD("max",                 "(DD)D", NativeDouble_Max),
    NATIVE_METHOD("min",                 "(DD)D", NativeDouble_Min),
};

#endif /* __FLINT_NATIVE_DOUBLE_H */
