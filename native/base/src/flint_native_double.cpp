
#include <math.h>
#include <cstdint>
#include "flint_native_double.h"

static inline int64_t doubleToLongBits(double v) {
    if (isnan(v))
        return 0x7FF8000000000000LL;
    return __builtin_bit_cast(int64_t, v);
}

jbool NativeDouble_IsNaN(FNIEnv *env, jdouble v) {
    (void)env;
    return isnan((double)v) ? 1 : 0;
}

jbool NativeDouble_IsInfinite(FNIEnv *env, jdouble v) {
    (void)env;
    return isinf((double)v) ? 1 : 0;
}

jbool NativeDouble_IsFinite(FNIEnv *env, jdouble d) {
    (void)env;
    return isfinite((double)d) ? 1 : 0;
}

jint NativeDouble_HashCode(FNIEnv *env, jdouble value) {
    (void)env;
    uint64_t bits = (uint64_t)doubleToLongBits((double)value);
    return (jint)(bits ^ (bits >> 32));
}

jlong NativeDouble_DoubleToLongBits(FNIEnv *env, jdouble value) {
    (void)env;
    return doubleToLongBits((double)value);
}

jlong NativeDouble_DoubleToRawLongBits(FNIEnv *env, jdouble value) {
    (void)env;
    return (jlong)__builtin_bit_cast(int64_t, (double)value);
}

jdouble NativeDouble_LongBitsToDouble(FNIEnv *env, jlong bits) {
    (void)env;
    return (jdouble)__builtin_bit_cast(double, (int64_t)bits);
}

jint NativeDouble_Compare(FNIEnv *env, jdouble d1, jdouble d2) {
    (void)env;
    double a = (double)d1;
    double b = (double)d2;
    if (a < b)
        return -1;
    if (a > b)
        return 1;

    int64_t thisBits = doubleToLongBits(a);
    int64_t anotherBits = doubleToLongBits(b);

    return (thisBits == anotherBits) ? 0 : ((thisBits < anotherBits) ? -1 : 1);
}

jdouble NativeDouble_Sum(FNIEnv *env, jdouble a, jdouble b) {
    (void)env;
    return (jdouble)((double)a + (double)b);
}

jdouble NativeDouble_Max(FNIEnv *env, jdouble a, jdouble b) {
    (void)env;
    double va = (double)a;
    double vb = (double)b;
    if (isnan(va))
        return va;
    if (isnan(vb))
        return vb;
    if (va == 0.0 && vb == 0.0 && signbit(va))
        return vb;
    return (va >= vb) ? va : vb;
}

jdouble NativeDouble_Min(FNIEnv *env, jdouble a, jdouble b) {
    (void)env;
    double va = (double)a;
    double vb = (double)b;
    if (isnan(va))
        return va;
    if (isnan(vb))
        return vb;
    if (va == 0.0 && vb == 0.0 && signbit(vb))
        return vb;
    return (va <= vb) ? va : vb;
}
