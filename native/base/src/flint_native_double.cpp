
#include "flint_native_double.h"

jlong NativeDouble_DoubleToRawLongBits(FNIEnv *env, jdouble value) {
    (void)env;
    return (jlong)__builtin_bit_cast(int64_t, (double)value);
}

jdouble NativeDouble_LongBitsToDouble(FNIEnv *env, jlong bits) {
    (void)env;
    return (jdouble)__builtin_bit_cast(double, (int64_t)bits);
}
