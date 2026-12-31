
#include <bit>
#include <cstdint>
#include <string.h>
#include "flint.h"
#include "flint_java_string.h"
#include "flint_array_object.h"
#include "flint_native_integer.h"

static inline __attribute__((always_inline)) uint32_t parallelSuffix(uint32_t x) {
    x ^= x << 1;
    x ^= x << 2;
    x ^= x << 4;
    x ^= x << 8;
    x ^= x << 16;
    return x;
}

jstring NativeInteger_ToString(FNIEnv *env, jint i) {
    char tmp[12];
    char *p = tmp + sizeof(tmp);
    uint32_t u = (i < 0) ? (0U - (uint32_t)i) : (uint32_t)i;
    do {
        *--p = (char)('0' + (u % 10U));
        u /= 10U;
    } while (u != 0);
    if (i < 0)
        *--p = '-';
    uint32_t len = (uint32_t)((tmp + sizeof(tmp)) - p);

    FExec *exec = (FExec *)env;
    Flint *flint = exec->getFlint();
    JString *ret = (JString *)flint->newObject(exec, flint->getClassOfString(exec));
    if (ret == NULL)
        return NULL;
    jbyteArray buf = env->newByteArray(len);
    if (buf == NULL) {
        flint->freeObject(ret);
        return NULL;
    }
    memcpy(buf->getData(), p, len);
    ret->setValue(buf);
    ret->setCoder(0);
    ret->setHash(0);
    ret->setHashIsZero(false);
    return ret;
}

jint NativeInteger_StringSize(FNIEnv *env, jint x) {
    (void)env;
    int32_t d = 1;
    if (x >= 0) {
        d = 0;
        x = -x;
    }
    int32_t p = -10;
    for (int32_t i = 1; i < 9; i++) {
        if (x > p)
            return i + d;
        p = 10 * p;
    }
    return (x > p ? 9 : 10) + d;
}

jint NativeInteger_Compare(FNIEnv *env, jint x, jint y) {
    (void)env;
    return (x < y) ? -1 : ((x == y) ? 0 : 1);
}

jint NativeInteger_CompareUnsigned(FNIEnv *env, jint x, jint y) {
    (void)env;
    return ((uint32_t)x < (uint32_t)y) ? -1 : ((x == y) ? 0 : 1);
}

jlong NativeInteger_ToUnsignedLong(FNIEnv *env, jint x) {
    (void)env;
    return (int64_t)(uint32_t)x;
}

jint NativeInteger_DivideUnsigned(FNIEnv *env, jint dividend, jint divisor) {
    if (divisor == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return -1;
    }
    return (jint)((uint32_t)dividend / (uint32_t)divisor);
}

jint NativeInteger_RemainderUnsigned(FNIEnv *env, jint dividend, jint divisor) {
    if (divisor == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return -1;
    }
    return (jint)((uint32_t)dividend % (uint32_t)divisor);
}

jint NativeInteger_HighestOneBit(FNIEnv *env, jint i) {
    (void)env;
    return (i == 0) ? 0 : (jint)(0x80000000U >> std::countl_zero((uint32_t)i));
}

jint NativeInteger_LowestOneBit(FNIEnv *env, jint i) {
    (void)env;
    uint32_t u = (uint32_t)i;
    return (jint)(u & -u);
}

jint NativeInteger_NumberOfLeadingZeros(FNIEnv *env, jint i) {
    (void)env;
    return (jint)std::countl_zero((uint32_t)i);
}

jint NativeInteger_NumberOfTrailingZeros(FNIEnv *env, jint i) {
    (void)env;
    return (jint)std::countr_zero((uint32_t)i);
}

jint NativeInteger_BitCount(FNIEnv *env, jint i) {
    (void)env;
    return (jint)std::popcount((uint32_t)i);
}

jint NativeInteger_RotateLeft(FNIEnv *env, jint i, jint distance) {
    (void)env;
    return (jint)std::rotl((uint32_t)i, distance);
}

jint NativeInteger_RotateRight(FNIEnv *env, jint i, jint distance) {
    (void)env;
    return (jint)std::rotr((uint32_t)i, distance);
}

jint NativeInteger_Reverse(FNIEnv *env, jint i) {
    (void)env;
    uint32_t u = (uint32_t)i;
    u = ((u & 0x55555555U) << 1) | ((u >> 1) & 0x55555555U);
    u = ((u & 0x33333333U) << 2) | ((u >> 2) & 0x33333333U);
    u = ((u & 0x0F0F0F0FU) << 4) | ((u >> 4) & 0x0F0F0F0FU);
    return (jint)__builtin_bswap32(u);
}

jint NativeInteger_Compress(FNIEnv *env, jint i, jint mask) {
    (void)env;
    uint32_t u = (uint32_t)i;
    uint32_t m = (uint32_t)mask;
    u = u & m;
    uint32_t maskCount = ~m << 1;

    for (uint32_t j = 0; j < 5; j++) {
        uint32_t maskPrefix = parallelSuffix(maskCount);
        uint32_t maskMove = maskPrefix & m;
        m = (m ^ maskMove) | (maskMove >> (1U << j));
        uint32_t t = u & maskMove;
        u = (u ^ t) | (t >> (1U << j));
        maskCount = maskCount & ~maskPrefix;
    }
    return (jint)u;
}

jint NativeInteger_Expand(FNIEnv *env, jint i, jint mask) {
    (void)env;
    uint32_t u = (uint32_t)i;
    uint32_t m = (uint32_t)mask;
    uint32_t originalMask = m;
    uint32_t maskCount = ~m << 1;
    uint32_t maskPrefix = parallelSuffix(maskCount);
    uint32_t maskMove1 = maskPrefix & m;
    m = (m ^ maskMove1) | (maskMove1 >> (1U << 0));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint32_t maskMove2 = maskPrefix & m;
    m = (m ^ maskMove2) | (maskMove2 >> (1U << 1));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint32_t maskMove3 = maskPrefix & m;
    m = (m ^ maskMove3) | (maskMove3 >> (1U << 2));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint32_t maskMove4 = maskPrefix & m;
    m = (m ^ maskMove4) | (maskMove4 >> (1U << 3));
    maskCount = maskCount & ~maskPrefix;

    maskPrefix = parallelSuffix(maskCount);
    uint32_t maskMove5 = maskPrefix & m;

    uint32_t t = u << (1U << 4);
    u = (u & ~maskMove5) | (t & maskMove5);
    t = u << (1U << 3);
    u = (u & ~maskMove4) | (t & maskMove4);
    t = u << (1U << 2);
    u = (u & ~maskMove3) | (t & maskMove3);
    t = u << (1U << 1);
    u = (u & ~maskMove2) | (t & maskMove2);
    t = u << (1U << 0);
    u = (u & ~maskMove1) | (t & maskMove1);

    return (jint)(u & originalMask);
}

jint NativeInteger_Signum(FNIEnv *env, jint i) {
    (void)env;
    return (i > 0) - (i < 0);
}

jint NativeInteger_ReverseBytes(FNIEnv *env, jint i) {
    (void)env;
    return (jint)__builtin_bswap32((uint32_t)i);
}

jint NativeInteger_Sum(FNIEnv *env, jint a, jint b) {
    (void)env;
    return (jint)((uint32_t)a + (uint32_t)b);
}

jint NativeInteger_Max(FNIEnv *env, jint a, jint b) {
    (void)env;
    return (a > b) ? a : b;
}

jint NativeInteger_Min(FNIEnv *env, jint a, jint b) {
    (void)env;
    return (a < b) ? a : b;
}
