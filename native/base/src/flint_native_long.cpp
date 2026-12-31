
#include <bit>
#include <cstdint>
#include "flint_native_long.h"

static inline __attribute__((always_inline)) uint64_t parallelSuffix(uint64_t x) {
    x ^= x << 1;
    x ^= x << 2;
    x ^= x << 4;
    x ^= x << 8;
    x ^= x << 16;
    x ^= x << 32;
    return x;
}

jint NativeLong_StringSize(FNIEnv *env, jlong x) {
    (void)env;
    int64_t v = x;
    int32_t d = 1;
    if (v >= 0) {
        d = 0;
        v = -v;
    }
    int64_t p = -10;
    for (int32_t i = 1; i < 18; i++) {
        if (v > p)
            return i + d;
        p = 10 * p;
    }
    return (v > p ? 18 : 19) + d;
}

jint NativeLong_Compare(FNIEnv *env, jlong x, jlong y) {
    (void)env;
    int64_t a = x;
    int64_t b = y;
    return (a < b) ? -1 : ((a == b) ? 0 : 1);
}

jint NativeLong_CompareUnsigned(FNIEnv *env, jlong x, jlong y) {
    (void)env;
    uint64_t a = (uint64_t)(int64_t)x;
    uint64_t b = (uint64_t)(int64_t)y;
    return (a < b) ? -1 : ((a == b) ? 0 : 1);
}

jlong NativeLong_DivideUnsigned(FNIEnv *env, jlong dividend, jlong divisor) {
    uint64_t b = (uint64_t)(int64_t)divisor;
    if (b == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return (int64_t)-1;
    }
    uint64_t a = (uint64_t)(int64_t)dividend;
    return (int64_t)(a / b);
}

jlong NativeLong_RemainderUnsigned(FNIEnv *env, jlong dividend, jlong divisor) {
    uint64_t b = (uint64_t)(int64_t)divisor;
    if (b == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return (int64_t)-1;
    }
    uint64_t a = (uint64_t)(int64_t)dividend;
    return (int64_t)(a % b);
}

jlong NativeLong_HighestOneBit(FNIEnv *env, jlong i) {
    (void)env;
    uint64_t u = (uint64_t)(int64_t)i;
    return (u == 0) ? (int64_t)0 : (int64_t)(0x8000000000000000ULL >> std::countl_zero(u));
}

jlong NativeLong_LowestOneBit(FNIEnv *env, jlong i) {
    (void)env;
    uint64_t u = (uint64_t)(int64_t)i;
    return (int64_t)(u & -u);
}

jint NativeLong_NumberOfLeadingZeros(FNIEnv *env, jlong i) {
    (void)env;
    return (jint)std::countl_zero((uint64_t)(int64_t)i);
}

jint NativeLong_NumberOfTrailingZeros(FNIEnv *env, jlong i) {
    (void)env;
    return (jint)std::countr_zero((uint64_t)(int64_t)i);
}

jint NativeLong_BitCount(FNIEnv *env, jlong i) {
    (void)env;
    return (jint)std::popcount((uint64_t)(int64_t)i);
}

jlong NativeLong_RotateLeft(FNIEnv *env, jlong i, jint distance) {
    (void)env;
    return (int64_t)std::rotl((uint64_t)(int64_t)i, distance);
}

jlong NativeLong_RotateRight(FNIEnv *env, jlong i, jint distance) {
    (void)env;
    return (int64_t)std::rotr((uint64_t)(int64_t)i, distance);
}

jlong NativeLong_Reverse(FNIEnv *env, jlong i) {
    (void)env;
    uint64_t u = (uint64_t)(int64_t)i;
    u = ((u & 0x5555555555555555ULL) << 1) | ((u >> 1) & 0x5555555555555555ULL);
    u = ((u & 0x3333333333333333ULL) << 2) | ((u >> 2) & 0x3333333333333333ULL);
    u = ((u & 0x0F0F0F0F0F0F0F0FULL) << 4) | ((u >> 4) & 0x0F0F0F0F0F0F0F0FULL);
    return (int64_t)__builtin_bswap64(u);
}

jlong NativeLong_Compress(FNIEnv *env, jlong i, jlong mask) {
    (void)env;
    uint64_t u = (uint64_t)(int64_t)i;
    uint64_t m = (uint64_t)(int64_t)mask;
    u = u & m;
    uint64_t maskCount = ~m << 1;

    for (uint32_t j = 0; j < 6; j++) {
        uint64_t maskPrefix = parallelSuffix(maskCount);
        uint64_t maskMove = maskPrefix & m;
        m = (m ^ maskMove) | (maskMove >> (1U << j));
        uint64_t t = u & maskMove;
        u = (u ^ t) | (t >> (1U << j));
        maskCount = maskCount & ~maskPrefix;
    }
    return (int64_t)u;
}

jlong NativeLong_Expand(FNIEnv *env, jlong i, jlong mask) {
    (void)env;
    uint64_t u = (uint64_t)(int64_t)i;
    uint64_t m = (uint64_t)(int64_t)mask;
    uint64_t originalMask = m;
    uint64_t maskCount = ~m << 1;
    uint64_t maskPrefix = parallelSuffix(maskCount);
    uint64_t maskMove1 = maskPrefix & m;
    m = (m ^ maskMove1) | (maskMove1 >> (1U << 0));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint64_t maskMove2 = maskPrefix & m;
    m = (m ^ maskMove2) | (maskMove2 >> (1U << 1));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint64_t maskMove3 = maskPrefix & m;
    m = (m ^ maskMove3) | (maskMove3 >> (1U << 2));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint64_t maskMove4 = maskPrefix & m;
    m = (m ^ maskMove4) | (maskMove4 >> (1U << 3));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint64_t maskMove5 = maskPrefix & m;
    m = (m ^ maskMove5) | (maskMove5 >> (1U << 4));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint64_t maskMove6 = maskPrefix & m;

    uint64_t t = u << (1U << 5);
    u = (u & ~maskMove6) | (t & maskMove6);
    t = u << (1U << 4);
    u = (u & ~maskMove5) | (t & maskMove5);
    t = u << (1U << 3);
    u = (u & ~maskMove4) | (t & maskMove4);
    t = u << (1U << 2);
    u = (u & ~maskMove3) | (t & maskMove3);
    t = u << (1U << 1);
    u = (u & ~maskMove2) | (t & maskMove2);
    t = u << (1U << 0);
    u = (u & ~maskMove1) | (t & maskMove1);

    return (int64_t)(u & originalMask);
}

jint NativeLong_Signum(FNIEnv *env, jlong i) {
    (void)env;
    int64_t v = i;
    return (v > 0) - (v < 0);
}

jlong NativeLong_ReverseBytes(FNIEnv *env, jlong i) {
    (void)env;
    return (int64_t)__builtin_bswap64((uint64_t)(int64_t)i);
}

jlong NativeLong_Sum(FNIEnv *env, jlong a, jlong b) {
    (void)env;
    return (int64_t)((uint64_t)(int64_t)a + (uint64_t)(int64_t)b);
}

jlong NativeLong_Max(FNIEnv *env, jlong a, jlong b) {
    (void)env;
    int64_t va = a;
    int64_t vb = b;
    return (va > vb) ? va : vb;
}

jlong NativeLong_Min(FNIEnv *env, jlong a, jlong b) {
    (void)env;
    int64_t va = a;
    int64_t vb = b;
    return (va < vb) ? va : vb;
}
