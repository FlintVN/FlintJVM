
#include <math.h>
#include <cstdint>
#include "flint_native_float.h"

static inline int32_t floatToIntBits(float v) {
    if (isnan(v))
        return 0x7FC00000;
    return __builtin_bit_cast(int32_t, v);
}

jbool NativeFloat_IsNaN(FNIEnv *env, jfloat v) {
    (void)env;
    return isnan((float)v) ? 1 : 0;
}

jbool NativeFloat_IsInfinite(FNIEnv *env, jfloat v) {
    (void)env;
    return isinf((float)v) ? 1 : 0;
}

jbool NativeFloat_IsFinite(FNIEnv *env, jfloat f) {
    (void)env;
    return isfinite((float)f) ? 1 : 0;
}

jint NativeFloat_HashCode(FNIEnv *env, jfloat value) {
    (void)env;
    return floatToIntBits((float)value);
}

jint NativeFloat_FloatToIntBits(FNIEnv *env, jfloat value) {
    (void)env;
    return floatToIntBits((float)value);
}

jint NativeFloat_FloatToRawIntBits(FNIEnv *env, jfloat value) {
    (void)env;
    return (jint)__builtin_bit_cast(int32_t, (float)value);
}

jfloat NativeFloat_IntBitsToFloat(FNIEnv *env, jint bits) {
    (void)env;
    return (jfloat)__builtin_bit_cast(float, bits);
}

jfloat NativeFloat_Float16ToFloat(FNIEnv *env, jshort floatBinary16) {
    (void)env;
    uint32_t bin16arg = (uint16_t)floatBinary16;
    uint32_t bin16SignBit = bin16arg & 0x8000U;
    uint32_t bin16ExpBits = bin16arg & 0x7C00U;
    uint32_t bin16SignifBits = bin16arg & 0x03FFU;

    float sign = (bin16SignBit != 0) ? -1.0f : 1.0f;
    int32_t bin16Exp = (int32_t)(bin16ExpBits >> 10) - 15;

    if (bin16Exp == -15)
        return (jfloat)(sign * (0x1p-24f * (float)bin16SignifBits));
    if (bin16Exp == 16) {
        if (bin16SignifBits == 0)
            return (jfloat)(sign * INFINITY);
        uint32_t bits = (bin16SignBit << 16) | 0x7FC00000U | (bin16SignifBits << 13);
        return (jfloat)__builtin_bit_cast(float, bits);
    }

    uint32_t floatExpBits = (uint32_t)(bin16Exp + 127) << 23;
    uint32_t bits = (bin16SignBit << 16) | floatExpBits | (bin16SignifBits << 13);
    return (jfloat)__builtin_bit_cast(float, bits);
}

jshort NativeFloat_FloatToFloat16(FNIEnv *env, jfloat f) {
    (void)env;
    float v = (float)f;
    uint32_t doppel = __builtin_bit_cast(uint32_t, v);
    uint32_t signBit = (doppel & 0x80000000U) >> 16;

    if (isnan(v)) {
        return (jshort)(signBit | 0x7C00U |
            ((doppel & 0x007FE000U) >> 13) |
            ((doppel & 0x00001FF0U) >> 4) |
            (doppel & 0x0000000FU));
    }

    float absF = fabsf(v);

    if (absF >= (0x1.ffcp15f + 0x0.002p15f))
        return (jshort)(signBit | 0x7C00U);

    if (absF <= 0x1.0p-24f * 0.5f)
        return (jshort)signBit;

    int32_t exp = (int32_t)((doppel & 0x7F800000U) >> 23) - 127;

    int32_t expDelta = 0;
    uint32_t msb = 0;
    if (exp < -14) {
        expDelta = -14 - exp;
        exp = -15;
        msb = 0x00800000U;
    }
    uint32_t fSignifBits = (doppel & 0x007FFFFFU) | msb;

    uint32_t signifBits = fSignifBits >> (13 + expDelta);

    uint32_t lsb = fSignifBits & (1U << (13 + expDelta));
    uint32_t round = fSignifBits & (1U << (12 + expDelta));
    uint32_t sticky = fSignifBits & ((1U << (12 + expDelta)) - 1U);

    if (round != 0 && ((lsb | sticky) != 0))
        signifBits++;

    return (jshort)(signBit | (((uint32_t)(exp + 15) << 10) + signifBits));
}

jint NativeFloat_Compare(FNIEnv *env, jfloat f1, jfloat f2) {
    (void)env;
    float a = (float)f1;
    float b = (float)f2;
    if (a < b)
        return -1;
    if (a > b)
        return 1;

    int32_t thisBits = floatToIntBits(a);
    int32_t anotherBits = floatToIntBits(b);

    return (thisBits == anotherBits) ? 0 : ((thisBits < anotherBits) ? -1 : 1);
}

jfloat NativeFloat_Sum(FNIEnv *env, jfloat a, jfloat b) {
    (void)env;
    return (jfloat)((float)a + (float)b);
}

jfloat NativeFloat_Max(FNIEnv *env, jfloat a, jfloat b) {
    (void)env;
    float va = (float)a;
    float vb = (float)b;
    if (isnan(va))
        return va;
    if (isnan(vb))
        return vb;
    if (va == 0.0f && vb == 0.0f && signbit(va))
        return vb;
    return (va >= vb) ? va : vb;
}

jfloat NativeFloat_Min(FNIEnv *env, jfloat a, jfloat b) {
    (void)env;
    float va = (float)a;
    float vb = (float)b;
    if (isnan(va))
        return va;
    if (isnan(vb))
        return vb;
    if (va == 0.0f && vb == 0.0f && signbit(vb))
        return vb;
    return (va <= vb) ? va : vb;
}
