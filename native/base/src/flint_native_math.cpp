
#include <math.h>
#include <inttypes.h>
#include <cstdint>
#include "flint_native_math.h"

static inline float maxFloat(float a, float b) {
    if (isnan(a))
        return a;
    if (isnan(b))
        return b;
    if (a == 0.0f && b == 0.0f && signbit(a))
        return b;
    return (a >= b) ? a : b;
}

static inline double maxDouble(double a, double b) {
    if (isnan(a))
        return a;
    if (isnan(b))
        return b;
    if (a == 0.0 && b == 0.0 && signbit(a))
        return b;
    return (a >= b) ? a : b;
}

static inline float minFloat(float a, float b) {
    if (isnan(a))
        return a;
    if (isnan(b))
        return b;
    if (a == 0.0f && b == 0.0f && signbit(b))
        return b;
    return (a <= b) ? a : b;
}

static inline double minDouble(double a, double b) {
    if (isnan(a))
        return a;
    if (isnan(b))
        return b;
    if (a == 0.0 && b == 0.0 && signbit(b))
        return b;
    return (a <= b) ? a : b;
}

static inline int64_t multiplyHigh64(int64_t x, int64_t y) {
    int64_t x1 = x >> 32;
    uint64_t x2 = (uint64_t)x & 0xFFFFFFFFULL;
    int64_t y1 = y >> 32;
    uint64_t y2 = (uint64_t)y & 0xFFFFFFFFULL;

    uint64_t z2 = x2 * y2;
    int64_t t = x1 * (int64_t)y2 + (int64_t)(z2 >> 32);
    int64_t z1 = t & 0xFFFFFFFFLL;
    int64_t z0 = t >> 32;
    z1 += (int64_t)x2 * y1;

    return x1 * y1 + z0 + (z1 >> 32);
}

static inline int64_t floorDiv64(FNIEnv *env, int64_t x, int64_t y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT64_MIN && y == -1)
        return INT64_MIN;
    int64_t q = x / y;
    if ((x ^ y) < 0 && (x % y != 0))
        return q - 1;
    return q;
}

static inline int64_t floorMod64(FNIEnv *env, int64_t x, int64_t y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT64_MIN && y == -1)
        return 0;
    int64_t r = x % y;
    if ((x ^ y) < 0 && r != 0)
        return r + y;
    return r;
}

static inline int64_t ceilDiv64(FNIEnv *env, int64_t x, int64_t y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT64_MIN && y == -1)
        return INT64_MIN;
    int64_t q = x / y;
    if ((x ^ y) >= 0 && (x % y != 0))
        return q + 1;
    return q;
}

static inline int64_t ceilMod64(FNIEnv *env, int64_t x, int64_t y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT64_MIN && y == -1)
        return 0;
    int64_t r = x % y;
    if ((x ^ y) >= 0 && r != 0)
        return r - y;
    return r;
}

jdouble NativeMath_Sin(FNIEnv *env, jdouble a) {
    (void)env;
    return sin((double)a);
}

jdouble NativeMath_Cos(FNIEnv *env, jdouble a) {
    (void)env;
    return cos((double)a);
}

jdouble NativeMath_Tan(FNIEnv *env, jdouble a) {
    (void)env;
    return tan((double)a);
}

jdouble NativeMath_Asin(FNIEnv *env, jdouble a) {
    (void)env;
    return asin((double)a);
}

jdouble NativeMath_Acos(FNIEnv *env, jdouble a) {
    (void)env;
    return acos((double)a);
}

jdouble NativeMath_Atan(FNIEnv *env, jdouble a) {
    (void)env;
    return atan((double)a);
}

jdouble NativeMath_ToRadians(FNIEnv *env, jdouble angdeg) {
    (void)env;
    return (double)angdeg * 0.017453292519943295;
}

jdouble NativeMath_ToDegrees(FNIEnv *env, jdouble angrad) {
    (void)env;
    return (double)angrad * 57.29577951308232;
}

jdouble NativeMath_Exp(FNIEnv *env, jdouble a) {
    (void)env;
    return exp((double)a);
}

jdouble NativeMath_Log(FNIEnv *env, jdouble a) {
    (void)env;
    return log((double)a);
}

jdouble NativeMath_Log10(FNIEnv *env, jdouble a) {
    (void)env;
    return log10((double)a);
}

jdouble NativeMath_Sqrt(FNIEnv *env, jdouble a) {
    (void)env;
    return sqrt((double)a);
}

jdouble NativeMath_Cbrt(FNIEnv *env, jdouble a) {
    (void)env;
    return cbrt((double)a);
}

jdouble NativeMath_IEEEremainder(FNIEnv *env, jdouble f1, jdouble f2) {
    (void)env;
    return remainder((double)f1, (double)f2);
}

jdouble NativeMath_Ceil(FNIEnv *env, jdouble a) {
    (void)env;
    return ceil((double)a);
}

jdouble NativeMath_Floor(FNIEnv *env, jdouble a) {
    (void)env;
    return floor((double)a);
}

jdouble NativeMath_Rint(FNIEnv *env, jdouble a) {
    (void)env;
    return rint((double)a);
}

jdouble NativeMath_Atan2(FNIEnv *env, jdouble y, jdouble x) {
    (void)env;
    return atan2((double)y, (double)x);
}

jdouble NativeMath_Pow(FNIEnv *env, jdouble a, jdouble b) {
    (void)env;
    return pow((double)a, (double)b);
}

jint NativeMath_RoundF(FNIEnv *env, jfloat a) {
    (void)env;
    float v = (float)a;
    uint32_t bits = __builtin_bit_cast(uint32_t, v);
    int32_t biasedExp = (int32_t)((bits & 0x7F800000U) >> 23);
    int32_t shift = 149 - biasedExp;
    if ((shift & ~31) == 0) {
        int32_t r = (int32_t)((bits & 0x007FFFFFU) | 0x00800000U);
        if ((int32_t)bits < 0)
            r = -r;
        return ((r >> shift) + 1) >> 1;
    }
    if (isnan(v))
        return 0;
    if (v >= 2147483648.0f)
        return INT32_MAX;
    if (v <= -2147483648.0f)
        return INT32_MIN;
    return (jint)v;
}

jlong NativeMath_RoundD(FNIEnv *env, jdouble a) {
    (void)env;
    double v = (double)a;
    uint64_t bits = __builtin_bit_cast(uint64_t, v);
    int64_t biasedExp = (int64_t)((bits & 0x7FF0000000000000ULL) >> 52);
    int64_t shift = 1074 - biasedExp;
    if ((shift & ~63LL) == 0) {
        int64_t r = (int64_t)((bits & 0x000FFFFFFFFFFFFFULL) | 0x0010000000000000ULL);
        if ((int64_t)bits < 0)
            r = -r;
        return ((r >> shift) + 1) >> 1;
    }
    if (isnan(v))
        return (int64_t)0;
    if (v >= 9223372036854775808.0)
        return INT64_MAX;
    if (v <= -9223372036854775808.0)
        return INT64_MIN;
    return (int64_t)v;
}

jint NativeMath_AddExactI(FNIEnv *env, jint x, jint y) {
    int32_t r;
    if (__builtin_add_overflow(x, y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return r;
}

jlong NativeMath_AddExactL(FNIEnv *env, jlong x, jlong y) {
    int64_t r;
    if (__builtin_add_overflow((int64_t)x, (int64_t)y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return r;
}

jint NativeMath_SubtractExactI(FNIEnv *env, jint x, jint y) {
    int32_t r;
    if (__builtin_sub_overflow(x, y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return r;
}

jlong NativeMath_SubtractExactL(FNIEnv *env, jlong x, jlong y) {
    int64_t r;
    if (__builtin_sub_overflow((int64_t)x, (int64_t)y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return r;
}

jint NativeMath_MultiplyExactI(FNIEnv *env, jint x, jint y) {
    int32_t r;
    if (__builtin_mul_overflow(x, y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return r;
}

jlong NativeMath_MultiplyExactLI(FNIEnv *env, jlong x, jint y) {
    int64_t r;
    if (__builtin_mul_overflow((int64_t)x, (int64_t)y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return r;
}

jlong NativeMath_MultiplyExactL(FNIEnv *env, jlong x, jlong y) {
    int64_t r;
    if (__builtin_mul_overflow((int64_t)x, (int64_t)y, &r)) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return r;
}

jint NativeMath_DivideExactI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return x / y;
}

jlong NativeMath_DivideExactL(FNIEnv *env, jlong x, jlong y) {
    int64_t vx = x;
    int64_t vy = y;
    if (vy == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return (int64_t)0;
    }
    if (vx == INT64_MIN && vy == -1) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return vx / vy;
}

jint NativeMath_FloorDivExactI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    int32_t q = x / y;
    if ((x ^ y) < 0 && (x % y != 0))
        return q - 1;
    return q;
}

jlong NativeMath_FloorDivExactL(FNIEnv *env, jlong x, jlong y) {
    int64_t vx = x;
    int64_t vy = y;
    if (vy == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return (int64_t)0;
    }
    if (vx == INT64_MIN && vy == -1) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    int64_t q = vx / vy;
    if ((vx ^ vy) < 0 && (vx % vy != 0))
        return q - 1;
    return q;
}

jint NativeMath_CeilDivExactI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    int32_t q = x / y;
    if ((x ^ y) >= 0 && (x % y != 0))
        return q + 1;
    return q;
}

jlong NativeMath_CeilDivExactL(FNIEnv *env, jlong x, jlong y) {
    int64_t vx = x;
    int64_t vy = y;
    if (vy == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return (int64_t)0;
    }
    if (vx == INT64_MIN && vy == -1) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    int64_t q = vx / vy;
    if ((vx ^ vy) >= 0 && (vx % vy != 0))
        return q + 1;
    return q;
}

jint NativeMath_IncrementExactI(FNIEnv *env, jint a) {
    if (a == INT32_MAX) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return a + 1;
}

jlong NativeMath_IncrementExactL(FNIEnv *env, jlong a) {
    int64_t v = a;
    if (v == INT64_MAX) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return v + 1;
}

jint NativeMath_DecrementExactI(FNIEnv *env, jint a) {
    if (a == INT32_MIN) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return a - 1;
}

jlong NativeMath_DecrementExactL(FNIEnv *env, jlong a) {
    int64_t v = a;
    if (v == INT64_MIN) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return v - 1;
}

jint NativeMath_NegateExactI(FNIEnv *env, jint a) {
    if (a == INT32_MIN) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return -a;
}

jlong NativeMath_NegateExactL(FNIEnv *env, jlong a) {
    int64_t v = a;
    if (v == INT64_MIN) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "long overflow");
        return (int64_t)0;
    }
    return -v;
}

jint NativeMath_ToIntExact(FNIEnv *env, jlong value) {
    int64_t v = value;
    if ((int32_t)v != v) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "integer overflow");
        return 0;
    }
    return (jint)v;
}

jlong NativeMath_MultiplyFull(FNIEnv *env, jint x, jint y) {
    (void)env;
    return (int64_t)x * (int64_t)y;
}

jlong NativeMath_MultiplyHigh(FNIEnv *env, jlong x, jlong y) {
    (void)env;
    return multiplyHigh64((int64_t)x, (int64_t)y);
}

jlong NativeMath_UnsignedMultiplyHigh(FNIEnv *env, jlong x, jlong y) {
    (void)env;
    int64_t vx = x;
    int64_t vy = y;
    uint64_t result = (uint64_t)multiplyHigh64(vx, vy);
    result += (uint64_t)(vy & (vx >> 63));
    result += (uint64_t)(vx & (vy >> 63));
    return (int64_t)result;
}

jint NativeMath_FloorDivI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1)
        return INT32_MIN;
    int32_t q = x / y;
    if ((x ^ y) < 0 && (x % y != 0))
        return q - 1;
    return q;
}

jlong NativeMath_FloorDivLI(FNIEnv *env, jlong x, jint y) {
    return floorDiv64(env, (int64_t)x, (int64_t)y);
}

jlong NativeMath_FloorDivL(FNIEnv *env, jlong x, jlong y) {
    return floorDiv64(env, (int64_t)x, (int64_t)y);
}

jint NativeMath_FloorModI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1)
        return 0;
    int32_t r = x % y;
    if ((x ^ y) < 0 && r != 0)
        return r + y;
    return r;
}

jint NativeMath_FloorModLI(FNIEnv *env, jlong x, jint y) {
    return (jint)floorMod64(env, (int64_t)x, (int64_t)y);
}

jlong NativeMath_FloorModL(FNIEnv *env, jlong x, jlong y) {
    return floorMod64(env, (int64_t)x, (int64_t)y);
}

jint NativeMath_CeilDivI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1)
        return INT32_MIN;
    int32_t q = x / y;
    if ((x ^ y) >= 0 && (x % y != 0))
        return q + 1;
    return q;
}

jlong NativeMath_CeilDivLI(FNIEnv *env, jlong x, jint y) {
    return ceilDiv64(env, (int64_t)x, (int64_t)y);
}

jlong NativeMath_CeilDivL(FNIEnv *env, jlong x, jlong y) {
    return ceilDiv64(env, (int64_t)x, (int64_t)y);
}

jint NativeMath_CeilModI(FNIEnv *env, jint x, jint y) {
    if (y == 0) {
        env->throwNew(env->findClass("java/lang/ArithmeticException"), "Divided by zero");
        return 0;
    }
    if (x == INT32_MIN && y == -1)
        return 0;
    int32_t r = x % y;
    if ((x ^ y) >= 0 && r != 0)
        return r - y;
    return r;
}

jint NativeMath_CeilModLI(FNIEnv *env, jlong x, jint y) {
    return (jint)ceilMod64(env, (int64_t)x, (int64_t)y);
}

jlong NativeMath_CeilModL(FNIEnv *env, jlong x, jlong y) {
    return ceilMod64(env, (int64_t)x, (int64_t)y);
}

jint NativeMath_AbsI(FNIEnv *env, jint a) {
    (void)env;
    return (a < 0) ? (jint)(-(uint32_t)a) : a;
}

jlong NativeMath_AbsL(FNIEnv *env, jlong a) {
    (void)env;
    int64_t v = a;
    return (v < 0) ? (int64_t)(-(uint64_t)v) : v;
}

jfloat NativeMath_AbsF(FNIEnv *env, jfloat a) {
    (void)env;
    uint32_t bits = __builtin_bit_cast(uint32_t, (float)a) & 0x7FFFFFFFU;
    return (jfloat)__builtin_bit_cast(float, bits);
}

jdouble NativeMath_AbsD(FNIEnv *env, jdouble a) {
    (void)env;
    uint64_t bits = __builtin_bit_cast(uint64_t, (double)a) & 0x7FFFFFFFFFFFFFFFULL;
    return (jdouble)__builtin_bit_cast(double, bits);
}

jint NativeMath_MaxI(FNIEnv *env, jint a, jint b) {
    (void)env;
    return (a >= b) ? a : b;
}

jlong NativeMath_MaxL(FNIEnv *env, jlong a, jlong b) {
    (void)env;
    int64_t va = a;
    int64_t vb = b;
    return (va >= vb) ? va : vb;
}

jfloat NativeMath_MaxF(FNIEnv *env, jfloat a, jfloat b) {
    (void)env;
    return maxFloat((float)a, (float)b);
}

jdouble NativeMath_MaxD(FNIEnv *env, jdouble a, jdouble b) {
    (void)env;
    return maxDouble((double)a, (double)b);
}

jint NativeMath_MinI(FNIEnv *env, jint a, jint b) {
    (void)env;
    return (a <= b) ? a : b;
}

jlong NativeMath_MinL(FNIEnv *env, jlong a, jlong b) {
    (void)env;
    int64_t va = a;
    int64_t vb = b;
    return (va <= vb) ? va : vb;
}

jfloat NativeMath_MinF(FNIEnv *env, jfloat a, jfloat b) {
    (void)env;
    return minFloat((float)a, (float)b);
}

jdouble NativeMath_MinD(FNIEnv *env, jdouble a, jdouble b) {
    (void)env;
    return minDouble((double)a, (double)b);
}

jint NativeMath_ClampLI(FNIEnv *env, jlong value, jint min, jint max) {
    if (min > max) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "%" PRId32 " > %" PRId32, min, max);
        return 0;
    }
    int64_t v = value;
    if (v < (int64_t)min)
        return min;
    if (v > (int64_t)max)
        return max;
    return (jint)v;
}

jfloat NativeMath_ClampF(FNIEnv *env, jfloat value, jfloat min, jfloat max) {
    float v = (float)value;
    float vmin = (float)min;
    float vmax = (float)max;
    if (!(vmin < vmax)) {
        if (isnan(vmin)) {
            env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "min is NaN");
            return 0.0f;
        }
        if (isnan(vmax)) {
            env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "max is NaN");
            return 0.0f;
        }
        if (vmin > vmax || (vmin == 0.0f && vmax == 0.0f && !signbit(vmin) && signbit(vmax))) {
            env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "%g > %g", (double)vmin, (double)vmax);
            return 0.0f;
        }
    }
    return minFloat(vmax, maxFloat(v, vmin));
}

jdouble NativeMath_SignumD(FNIEnv *env, jdouble d) {
    (void)env;
    double v = (double)d;
    return (v == 0.0 || isnan(v)) ? v : copysign(1.0, v);
}

jfloat NativeMath_SignumF(FNIEnv *env, jfloat f) {
    (void)env;
    float v = (float)f;
    return (v == 0.0f || isnan(v)) ? v : copysignf(1.0f, v);
}

jdouble NativeMath_Sinh(FNIEnv *env, jdouble x) {
    (void)env;
    return sinh((double)x);
}

jdouble NativeMath_Cosh(FNIEnv *env, jdouble x) {
    (void)env;
    return cosh((double)x);
}

jdouble NativeMath_Tanh(FNIEnv *env, jdouble x) {
    (void)env;
    return tanh((double)x);
}

jdouble NativeMath_Hypot(FNIEnv *env, jdouble x, jdouble y) {
    (void)env;
    return hypot((double)x, (double)y);
}

jdouble NativeMath_Expm1(FNIEnv *env, jdouble x) {
    (void)env;
    return expm1((double)x);
}

jdouble NativeMath_Log1p(FNIEnv *env, jdouble x) {
    (void)env;
    return log1p((double)x);
}

jfloat NativeMath_CopySignF(FNIEnv *env, jfloat magnitude, jfloat sign) {
    (void)env;
    return copysignf((float)magnitude, (float)sign);
}

jdouble NativeMath_CopySignD(FNIEnv *env, jdouble magnitude, jdouble sign) {
    (void)env;
    return copysign((double)magnitude, (double)sign);
}

jint NativeMath_GetExponentF(FNIEnv *env, jfloat f) {
    (void)env;
    uint32_t bits = __builtin_bit_cast(uint32_t, (float)f);
    return (jint)((bits & 0x7F800000U) >> 23) - 127;
}

jint NativeMath_GetExponentD(FNIEnv *env, jdouble d) {
    (void)env;
    uint64_t bits = __builtin_bit_cast(uint64_t, (double)d);
    return (jint)((bits & 0x7FF0000000000000ULL) >> 52) - 1023;
}

jdouble NativeMath_NextAfterD(FNIEnv *env, jdouble start, jdouble direction) {
    (void)env;
    double s = (double)start;
    double d = (double)direction;
    if (s > d) {
        if (s != 0.0) {
            uint64_t transducer = __builtin_bit_cast(uint64_t, s);
            transducer += ((int64_t)transducer > 0) ? (uint64_t)-1 : 1ULL;
            return (jdouble)__builtin_bit_cast(double, transducer);
        }
        return (jdouble)__builtin_bit_cast(double, 0x8000000000000001ULL);
    }
    else if (s < d) {
        uint64_t transducer = __builtin_bit_cast(uint64_t, s + 0.0);
        transducer += ((int64_t)transducer >= 0) ? 1ULL : (uint64_t)-1;
        return (jdouble)__builtin_bit_cast(double, transducer);
    }
    else if (s == d)
        return direction;
    else
        return s + d;
}

jfloat NativeMath_NextAfterF(FNIEnv *env, jfloat start, jdouble direction) {
    (void)env;
    float s = (float)start;
    double d = (double)direction;
    if ((double)s > d) {
        if (s != 0.0f) {
            uint32_t transducer = __builtin_bit_cast(uint32_t, s);
            transducer += ((int32_t)transducer > 0) ? (uint32_t)-1 : 1U;
            return (jfloat)__builtin_bit_cast(float, transducer);
        }
        return (jfloat)__builtin_bit_cast(float, 0x80000001U);
    }
    else if ((double)s < d) {
        uint32_t transducer = __builtin_bit_cast(uint32_t, s + 0.0f);
        transducer += ((int32_t)transducer >= 0) ? 1U : (uint32_t)-1;
        return (jfloat)__builtin_bit_cast(float, transducer);
    }
    else if ((double)s == d)
        return (jfloat)(float)d;
    else
        return s + (float)d;
}

jdouble NativeMath_NextUpD(FNIEnv *env, jdouble d) {
    (void)env;
    double v = (double)d;
    if (v < INFINITY) {
        uint64_t transducer = __builtin_bit_cast(uint64_t, v + 0.0);
        transducer += ((int64_t)transducer >= 0) ? 1ULL : (uint64_t)-1;
        return (jdouble)__builtin_bit_cast(double, transducer);
    }
    return d;
}

jfloat NativeMath_NextUpF(FNIEnv *env, jfloat f) {
    (void)env;
    float v = (float)f;
    if (v < INFINITY) {
        uint32_t transducer = __builtin_bit_cast(uint32_t, v + 0.0f);
        transducer += ((int32_t)transducer >= 0) ? 1U : (uint32_t)-1;
        return (jfloat)__builtin_bit_cast(float, transducer);
    }
    return f;
}

jdouble NativeMath_NextDownD(FNIEnv *env, jdouble d) {
    (void)env;
    double v = (double)d;
    if (isnan(v) || v == -INFINITY)
        return d;
    if (v == 0.0)
        return (jdouble)__builtin_bit_cast(double, 0x8000000000000001ULL);
    uint64_t transducer = __builtin_bit_cast(uint64_t, v);
    transducer += (v > 0.0) ? (uint64_t)-1 : 1ULL;
    return (jdouble)__builtin_bit_cast(double, transducer);
}

jfloat NativeMath_NextDownF(FNIEnv *env, jfloat f) {
    (void)env;
    float v = (float)f;
    if (isnan(v) || v == -INFINITY)
        return f;
    if (v == 0.0f)
        return (jfloat)__builtin_bit_cast(float, 0x80000001U);
    uint32_t transducer = __builtin_bit_cast(uint32_t, v);
    transducer += (v > 0.0f) ? (uint32_t)-1 : 1U;
    return (jfloat)__builtin_bit_cast(float, transducer);
}

jdouble NativeMath_ScalbD(FNIEnv *env, jdouble d, jint scaleFactor) {
    (void)env;
    return scalbn((double)d, scaleFactor);
}

jfloat NativeMath_ScalbF(FNIEnv *env, jfloat f, jint scaleFactor) {
    (void)env;
    return scalbnf((float)f, scaleFactor);
}
