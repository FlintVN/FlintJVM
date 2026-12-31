
#ifndef __FLINT_NATIVE_FLOAT_H
#define __FLINT_NATIVE_FLOAT_H

#include "flint_native.h"

jbool NativeFloat_IsNaN(FNIEnv *env, jfloat v);
jbool NativeFloat_IsInfinite(FNIEnv *env, jfloat v);
jbool NativeFloat_IsFinite(FNIEnv *env, jfloat f);
jint NativeFloat_HashCode(FNIEnv *env, jfloat value);
jint NativeFloat_FloatToIntBits(FNIEnv *env, jfloat value);
jint NativeFloat_FloatToRawIntBits(FNIEnv *env, jfloat value);
jfloat NativeFloat_IntBitsToFloat(FNIEnv *env, jint bits);
jfloat NativeFloat_Float16ToFloat(FNIEnv *env, jshort floatBinary16);
jshort NativeFloat_FloatToFloat16(FNIEnv *env, jfloat f);
jint NativeFloat_Compare(FNIEnv *env, jfloat f1, jfloat f2);
jfloat NativeFloat_Sum(FNIEnv *env, jfloat a, jfloat b);
jfloat NativeFloat_Max(FNIEnv *env, jfloat a, jfloat b);
jfloat NativeFloat_Min(FNIEnv *env, jfloat a, jfloat b);

inline constexpr NativeMethod floatMethods[] = {
    NATIVE_METHOD("isNaN",             "(F)Z",  NativeFloat_IsNaN),
    NATIVE_METHOD("isInfinite",        "(F)Z",  NativeFloat_IsInfinite),
    NATIVE_METHOD("isFinite",          "(F)Z",  NativeFloat_IsFinite),
    NATIVE_METHOD("hashCode",          "(F)I",  NativeFloat_HashCode),
    NATIVE_METHOD("floatToIntBits",    "(F)I",  NativeFloat_FloatToIntBits),
    NATIVE_METHOD("floatToRawIntBits", "(F)I",  NativeFloat_FloatToRawIntBits),
    NATIVE_METHOD("intBitsToFloat",    "(I)F",  NativeFloat_IntBitsToFloat),
    NATIVE_METHOD("float16ToFloat",    "(S)F",  NativeFloat_Float16ToFloat),
    NATIVE_METHOD("floatToFloat16",    "(F)S",  NativeFloat_FloatToFloat16),
    NATIVE_METHOD("compare",           "(FF)I", NativeFloat_Compare),
    NATIVE_METHOD("sum",               "(FF)F", NativeFloat_Sum),
    NATIVE_METHOD("max",               "(FF)F", NativeFloat_Max),
    NATIVE_METHOD("min",               "(FF)F", NativeFloat_Min),
};

#endif /* __FLINT_NATIVE_FLOAT_H */
