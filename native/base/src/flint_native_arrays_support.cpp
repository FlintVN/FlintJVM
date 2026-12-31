
#include <string.h>
#include "flint.h"
#include "flint_array_object.h"
#include "flint_native_arrays_support.h"

static bool checkMismatchBounds(FNIEnv *env, jarray a, jint aFromIndex, jarray b, jint bFromIndex, jint length) {
    if (a == NULL || b == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    int32_t aLen = (int32_t)a->getLength();
    int32_t bLen = (int32_t)b->getLength();
    if (aFromIndex < 0 || aFromIndex > aLen - length) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "Array index out of range: %d", aFromIndex);
        return false;
    }
    if (bFromIndex < 0 || bFromIndex > bLen - length) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "Array index out of range: %d", bFromIndex);
        return false;
    }
    return true;
}

template <typename T>
static jint mismatchIntegral(FNIEnv *env, jarray a, jint aFromIndex, jarray b, jint bFromIndex, jint length) {
    if (length <= 0)
        return -1;
    if (!checkMismatchBounds(env, a, aFromIndex, b, bFromIndex, length))
        return -1;
    if (a == b && aFromIndex == bFromIndex)
        return -1;
    const T *pa = (const T *)a->getData() + aFromIndex;
    const T *pb = (const T *)b->getData() + bFromIndex;
    if (memcmp(pa, pb, (size_t)length * sizeof(T)) == 0)
        return -1;
    for (int32_t i = 0; i < length; i++) {
        if (pa[i] != pb[i])
            return i;
    }
    return -1;
}

template <typename T>
static jint mismatchFloating(FNIEnv *env, jarray a, jint aFromIndex, jarray b, jint bFromIndex, jint length) {
    if (length <= 0)
        return -1;
    if (!checkMismatchBounds(env, a, aFromIndex, b, bFromIndex, length))
        return -1;
    const T *pa = (const T *)a->getData() + aFromIndex;
    const T *pb = (const T *)b->getData() + bFromIndex;
    for (int32_t i = 0; i < length; i++) {
        if (pa[i] != pb[i])
            return i;
    }
    return -1;
}

jint NativeArraysSupport_MismatchBool(FNIEnv *env, jboolArray a, jboolArray b, jint length) {
    return mismatchIntegral<int8_t>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchBoolRange(FNIEnv *env, jboolArray a, jint aFromIndex, jboolArray b, jint bFromIndex, jint length) {
    return mismatchIntegral<int8_t>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchByte(FNIEnv *env, jbyteArray a, jbyteArray b, jint length) {
    return mismatchIntegral<int8_t>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchByteRange(FNIEnv *env, jbyteArray a, jint aFromIndex, jbyteArray b, jint bFromIndex, jint length) {
    return mismatchIntegral<int8_t>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchChar(FNIEnv *env, jcharArray a, jcharArray b, jint length) {
    return mismatchIntegral<uint16_t>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchCharRange(FNIEnv *env, jcharArray a, jint aFromIndex, jcharArray b, jint bFromIndex, jint length) {
    return mismatchIntegral<uint16_t>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchShort(FNIEnv *env, jshortArray a, jshortArray b, jint length) {
    return mismatchIntegral<int16_t>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchShortRange(FNIEnv *env, jshortArray a, jint aFromIndex, jshortArray b, jint bFromIndex, jint length) {
    return mismatchIntegral<int16_t>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchInt(FNIEnv *env, jintArray a, jintArray b, jint length) {
    return mismatchIntegral<int32_t>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchIntRange(FNIEnv *env, jintArray a, jint aFromIndex, jintArray b, jint bFromIndex, jint length) {
    return mismatchIntegral<int32_t>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchFloat(FNIEnv *env, jfloatArray a, jfloatArray b, jint length) {
    return mismatchFloating<float>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchFloatRange(FNIEnv *env, jfloatArray a, jint aFromIndex, jfloatArray b, jint bFromIndex, jint length) {
    return mismatchFloating<float>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchLong(FNIEnv *env, jlongArray a, jlongArray b, jint length) {
    return mismatchIntegral<int64_t>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchLongRange(FNIEnv *env, jlongArray a, jint aFromIndex, jlongArray b, jint bFromIndex, jint length) {
    return mismatchIntegral<int64_t>(env, a, aFromIndex, b, bFromIndex, length);
}

jint NativeArraysSupport_MismatchDouble(FNIEnv *env, jdoubleArray a, jdoubleArray b, jint length) {
    return mismatchFloating<double>(env, a, 0, b, 0, length);
}

jint NativeArraysSupport_MismatchDoubleRange(FNIEnv *env, jdoubleArray a, jint aFromIndex, jdoubleArray b, jint bFromIndex, jint length) {
    return mismatchFloating<double>(env, a, aFromIndex, b, bFromIndex, length);
}
