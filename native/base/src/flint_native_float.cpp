
#include "flint_native_float.h"

jint NativeFloat_FloatToRawIntBits(FNIEnv *env, jfloat value) {
    (void)env;
    return (jint)__builtin_bit_cast(int32_t, (float)value);
}

jfloat NativeFloat_IntBitsToFloat(FNIEnv *env, jint bits) {
    (void)env;
    return (jfloat)__builtin_bit_cast(float, bits);
}
