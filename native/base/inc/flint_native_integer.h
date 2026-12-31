#ifndef __FLINT_NATIVE_INTEGER_H
#define __FLINT_NATIVE_INTEGER_H

#include "flint_native.h"

jstring NativeInteger_ToString(FNIEnv *env, jint i);
jint NativeInteger_StringSize(FNIEnv *env, jint x);
jint NativeInteger_Compare(FNIEnv *env, jint x, jint y);
jint NativeInteger_CompareUnsigned(FNIEnv *env, jint x, jint y);
jlong NativeInteger_ToUnsignedLong(FNIEnv *env, jint x);
jint NativeInteger_DivideUnsigned(FNIEnv *env, jint dividend, jint divisor);
jint NativeInteger_RemainderUnsigned(FNIEnv *env, jint dividend, jint divisor);
jint NativeInteger_HighestOneBit(FNIEnv *env, jint i);
jint NativeInteger_LowestOneBit(FNIEnv *env, jint i);
jint NativeInteger_NumberOfLeadingZeros(FNIEnv *env, jint i);
jint NativeInteger_NumberOfTrailingZeros(FNIEnv *env, jint i);
jint NativeInteger_BitCount(FNIEnv *env, jint i);
jint NativeInteger_RotateLeft(FNIEnv *env, jint i, jint distance);
jint NativeInteger_RotateRight(FNIEnv *env, jint i, jint distance);
jint NativeInteger_Reverse(FNIEnv *env, jint i);
jint NativeInteger_Compress(FNIEnv *env, jint i, jint mask);
jint NativeInteger_Expand(FNIEnv *env, jint i, jint mask);
jint NativeInteger_Signum(FNIEnv *env, jint i);
jint NativeInteger_ReverseBytes(FNIEnv *env, jint i);
jint NativeInteger_Sum(FNIEnv *env, jint a, jint b);
jint NativeInteger_Max(FNIEnv *env, jint a, jint b);
jint NativeInteger_Min(FNIEnv *env, jint a, jint b);

inline constexpr NativeMethod integerMethods[] = {
    NATIVE_METHOD("toString",              "(I)Ljava/lang/String;", NativeInteger_ToString),
    NATIVE_METHOD("stringSize",            "(I)I",  NativeInteger_StringSize),
    NATIVE_METHOD("compare",               "(II)I", NativeInteger_Compare),
    NATIVE_METHOD("compareUnsigned",       "(II)I", NativeInteger_CompareUnsigned),
    NATIVE_METHOD("toUnsignedLong",        "(I)J",  NativeInteger_ToUnsignedLong),
    NATIVE_METHOD("divideUnsigned",        "(II)I", NativeInteger_DivideUnsigned),
    NATIVE_METHOD("remainderUnsigned",     "(II)I", NativeInteger_RemainderUnsigned),
    NATIVE_METHOD("highestOneBit",         "(I)I",  NativeInteger_HighestOneBit),
    NATIVE_METHOD("lowestOneBit",          "(I)I",  NativeInteger_LowestOneBit),
    NATIVE_METHOD("numberOfLeadingZeros",  "(I)I",  NativeInteger_NumberOfLeadingZeros),
    NATIVE_METHOD("numberOfTrailingZeros", "(I)I",  NativeInteger_NumberOfTrailingZeros),
    NATIVE_METHOD("bitCount",              "(I)I",  NativeInteger_BitCount),
    NATIVE_METHOD("rotateLeft",            "(II)I", NativeInteger_RotateLeft),
    NATIVE_METHOD("rotateRight",           "(II)I", NativeInteger_RotateRight),
    NATIVE_METHOD("reverse",               "(I)I",  NativeInteger_Reverse),
    NATIVE_METHOD("compress",              "(II)I", NativeInteger_Compress),
    NATIVE_METHOD("expand",                "(II)I", NativeInteger_Expand),
    NATIVE_METHOD("signum",                "(I)I",  NativeInteger_Signum),
    NATIVE_METHOD("reverseBytes",          "(I)I",  NativeInteger_ReverseBytes),
    NATIVE_METHOD("sum",                   "(II)I", NativeInteger_Sum),
    NATIVE_METHOD("max",                   "(II)I", NativeInteger_Max),
    NATIVE_METHOD("min",                   "(II)I", NativeInteger_Min),
};

#endif /* __FLINT_NATIVE_INTEGER_H */
