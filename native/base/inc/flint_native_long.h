#ifndef __FLINT_NATIVE_LONG_H
#define __FLINT_NATIVE_LONG_H

#include "flint_native.h"

jint NativeLong_StringSize(FNIEnv *env, jlong x);
jint NativeLong_Compare(FNIEnv *env, jlong x, jlong y);
jint NativeLong_CompareUnsigned(FNIEnv *env, jlong x, jlong y);
jlong NativeLong_DivideUnsigned(FNIEnv *env, jlong dividend, jlong divisor);
jlong NativeLong_RemainderUnsigned(FNIEnv *env, jlong dividend, jlong divisor);
jlong NativeLong_HighestOneBit(FNIEnv *env, jlong i);
jlong NativeLong_LowestOneBit(FNIEnv *env, jlong i);
jint NativeLong_NumberOfLeadingZeros(FNIEnv *env, jlong i);
jint NativeLong_NumberOfTrailingZeros(FNIEnv *env, jlong i);
jint NativeLong_BitCount(FNIEnv *env, jlong i);
jlong NativeLong_RotateLeft(FNIEnv *env, jlong i, jint distance);
jlong NativeLong_RotateRight(FNIEnv *env, jlong i, jint distance);
jlong NativeLong_Reverse(FNIEnv *env, jlong i);
jlong NativeLong_Compress(FNIEnv *env, jlong i, jlong mask);
jlong NativeLong_Expand(FNIEnv *env, jlong i, jlong mask);
jint NativeLong_Signum(FNIEnv *env, jlong i);
jlong NativeLong_ReverseBytes(FNIEnv *env, jlong i);
jlong NativeLong_Sum(FNIEnv *env, jlong a, jlong b);
jlong NativeLong_Max(FNIEnv *env, jlong a, jlong b);
jlong NativeLong_Min(FNIEnv *env, jlong a, jlong b);

inline constexpr NativeMethod longMethods[] = {
    NATIVE_METHOD("stringSize",            "(J)I",  NativeLong_StringSize),
    NATIVE_METHOD("compare",               "(JJ)I", NativeLong_Compare),
    NATIVE_METHOD("compareUnsigned",       "(JJ)I", NativeLong_CompareUnsigned),
    NATIVE_METHOD("divideUnsigned",        "(JJ)J", NativeLong_DivideUnsigned),
    NATIVE_METHOD("remainderUnsigned",     "(JJ)J", NativeLong_RemainderUnsigned),
    NATIVE_METHOD("highestOneBit",         "(J)J",  NativeLong_HighestOneBit),
    NATIVE_METHOD("lowestOneBit",          "(J)J",  NativeLong_LowestOneBit),
    NATIVE_METHOD("numberOfLeadingZeros",  "(J)I",  NativeLong_NumberOfLeadingZeros),
    NATIVE_METHOD("numberOfTrailingZeros", "(J)I",  NativeLong_NumberOfTrailingZeros),
    NATIVE_METHOD("bitCount",              "(J)I",  NativeLong_BitCount),
    NATIVE_METHOD("rotateLeft",            "(JI)J", NativeLong_RotateLeft),
    NATIVE_METHOD("rotateRight",           "(JI)J", NativeLong_RotateRight),
    NATIVE_METHOD("reverse",               "(J)J",  NativeLong_Reverse),
    NATIVE_METHOD("compress",              "(JJ)J", NativeLong_Compress),
    NATIVE_METHOD("expand",                "(JJ)J", NativeLong_Expand),
    NATIVE_METHOD("signum",                "(J)I",  NativeLong_Signum),
    NATIVE_METHOD("reverseBytes",          "(J)J",  NativeLong_ReverseBytes),
    NATIVE_METHOD("sum",                   "(JJ)J", NativeLong_Sum),
    NATIVE_METHOD("max",                   "(JJ)J", NativeLong_Max),
    NATIVE_METHOD("min",                   "(JJ)J", NativeLong_Min),
};

#endif /* __FLINT_NATIVE_LONG_H */
