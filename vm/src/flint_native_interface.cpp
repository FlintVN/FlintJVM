
#include <string.h>
#include "flint.h"
#include "flint_native_interface.h"

extern uint8_t parseArgc(const char *desc);

jfloat::operator float() const {
    return __builtin_bit_cast(float, value);
}

void jfloat::operator=(float value) {
    this->value = __builtin_bit_cast(uint32_t, value);
}

#if ARCH_32BIT
jlong::operator int64_t() const {
    uint64_t ret;
    ((uint32_t *)&ret)[0] = low;
    ((uint32_t *)&ret)[1] = high;
    return ret;
}

void jlong::operator=(int64_t value) {
    low = ((uint32_t *)&value)[0];
    high = ((uint32_t *)&value)[1];
}

jdouble::operator double() const {
    double ret;
    ((uint32_t *)&ret)[0] = low;
    ((uint32_t *)&ret)[1] = high;
    return ret;
}

void jdouble::operator=(double value) {
    low = ((uint32_t *)&value)[0];
    high = ((uint32_t *)&value)[1];
}
#else
jlong::operator int64_t() const {
    return value;
}

void jlong::operator=(int64_t value) {
    this->value = value;
}

jdouble::operator double() const {
    return __builtin_bit_cast(double, value);
}

void jdouble::operator=(double value) {
    this->value = __builtin_bit_cast(uint64_t, value);
}
#endif

FNIEnv::FNIEnv(void) {

}
