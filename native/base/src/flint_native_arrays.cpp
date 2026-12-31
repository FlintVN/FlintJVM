
#include <string.h>
#include "flint.h"
#include "flint_array_object.h"
#include "flint_native_arrays.h"

static bool checkArrayRange(FNIEnv *env, jarray a, jint fromIndex, jint toIndex) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    int32_t arrayLength = (int32_t)a->getLength();
    if (fromIndex > toIndex) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "fromIndex(%d) > toIndex(%d)", fromIndex, toIndex);
        return false;
    }
    if (fromIndex < 0) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "Array index out of range: %d", fromIndex);
        return false;
    }
    if (toIndex > arrayLength) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "Array index out of range: %d", toIndex);
        return false;
    }
    return true;
}

static inline void fill16(uint16_t *dst, int32_t count, uint16_t val) {
    if (count <= 0) return;
    if ((uint8_t)val == (uint8_t)(val >> 8)) {
        memset(dst, (uint8_t)val, (size_t)count * sizeof(uint16_t));
        return;
    }
    for (int32_t i = 0; i < count; i++)
        dst[i] = val;
}

static inline void fill32(uint32_t *dst, int32_t count, uint32_t val) {
    if (count <= 0) return;
    uint8_t b = (uint8_t)val;
    if (val == ((uint32_t)b * 0x01010101U)) {
        memset(dst, b, (size_t)count * sizeof(uint32_t));
        return;
    }
    for (int32_t i = 0; i < count; i++)
        dst[i] = val;
}

static inline void fill64(uint64_t *dst, int32_t count, uint64_t val) {
    if (count <= 0) return;
    uint8_t b = (uint8_t)val;
    if (val == ((uint64_t)b * 0x0101010101010101ULL)) {
        memset(dst, b, (size_t)count * sizeof(uint64_t));
        return;
    }
    for (int32_t i = 0; i < count; i++)
        dst[i] = val;
}

static jclass getArrayCompType(FNIEnv *env, jarray array) {
    const char *typeName = array->getTypeName() + 1;
    if (typeName[0] == 'L') {
        typeName++;
        uint16_t length = 0;
        while (typeName[length] && typeName[length] != ';') length++;
        return env->findClass(typeName, length);
    }
    return env->findClass(typeName);
}

jvoid NativeArrays_FillLongRange(FNIEnv *env, jlongArray a, jint fromIndex, jint toIndex, jlong val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    fill64((uint64_t *)a->getData() + fromIndex, toIndex - fromIndex, (uint64_t)(int64_t)val);
}

jvoid NativeArrays_FillLong(FNIEnv *env, jlongArray a, jlong val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    fill64((uint64_t *)a->getData(), (int32_t)a->getLength(), (uint64_t)(int64_t)val);
}

jvoid NativeArrays_FillIntRange(FNIEnv *env, jintArray a, jint fromIndex, jint toIndex, jint val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    fill32((uint32_t *)a->getData() + fromIndex, toIndex - fromIndex, (uint32_t)val);
}

jvoid NativeArrays_FillInt(FNIEnv *env, jintArray a, jint val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    fill32((uint32_t *)a->getData(), (int32_t)a->getLength(), (uint32_t)val);
}

jvoid NativeArrays_FillShortRange(FNIEnv *env, jshortArray a, jint fromIndex, jint toIndex, jshort val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    fill16((uint16_t *)a->getData() + fromIndex, toIndex - fromIndex, (uint16_t)val);
}

jvoid NativeArrays_FillShort(FNIEnv *env, jshortArray a, jshort val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    fill16((uint16_t *)a->getData(), (int32_t)a->getLength(), (uint16_t)val);
}

jvoid NativeArrays_FillCharRange(FNIEnv *env, jcharArray a, jint fromIndex, jint toIndex, jchar val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    fill16(a->getData() + fromIndex, toIndex - fromIndex, (uint16_t)val);
}

jvoid NativeArrays_FillChar(FNIEnv *env, jcharArray a, jchar val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    fill16(a->getData(), (int32_t)a->getLength(), (uint16_t)val);
}

jvoid NativeArrays_FillByteRange(FNIEnv *env, jbyteArray a, jint fromIndex, jint toIndex, jbyte val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    int32_t count = toIndex - fromIndex;
    if (count > 0)
        memset(a->getData() + fromIndex, (uint8_t)val, (size_t)count);
}

jvoid NativeArrays_FillByte(FNIEnv *env, jbyteArray a, jbyte val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    uint32_t len = a->getLength();
    if (len > 0)
        memset(a->getData(), (uint8_t)val, (size_t)len);
}

jvoid NativeArrays_FillBoolRange(FNIEnv *env, jboolArray a, jint fromIndex, jint toIndex, jbool val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    int32_t count = toIndex - fromIndex;
    if (count > 0)
        memset(a->getData() + fromIndex, val ? 1 : 0, (size_t)count);
}

jvoid NativeArrays_FillBool(FNIEnv *env, jboolArray a, jbool val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    uint32_t len = a->getLength();
    if (len > 0)
        memset(a->getData(), val ? 1 : 0, (size_t)len);
}

jvoid NativeArrays_FillDoubleRange(FNIEnv *env, jdoubleArray a, jint fromIndex, jint toIndex, jdouble val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    double v = (double)val;
    fill64((uint64_t *)a->getData() + fromIndex, toIndex - fromIndex, __builtin_bit_cast(uint64_t, v));
}

jvoid NativeArrays_FillDouble(FNIEnv *env, jdoubleArray a, jdouble val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    double v = (double)val;
    fill64((uint64_t *)a->getData(), (int32_t)a->getLength(), __builtin_bit_cast(uint64_t, v));
}

jvoid NativeArrays_FillFloatRange(FNIEnv *env, jfloatArray a, jint fromIndex, jint toIndex, jfloat val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    float v = (float)val;
    fill32((uint32_t *)a->getData() + fromIndex, toIndex - fromIndex, __builtin_bit_cast(uint32_t, v));
}

jvoid NativeArrays_FillFloat(FNIEnv *env, jfloatArray a, jfloat val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    float v = (float)val;
    fill32((uint32_t *)a->getData(), (int32_t)a->getLength(), __builtin_bit_cast(uint32_t, v));
}

static void fillObjectSlice(FNIEnv *env, jobjectArray a, jint fromIndex, jint toIndex, jobject val) {
    int32_t count = toIndex - fromIndex;
    if (count <= 0)
        return;
    jobject *dst = a->getData() + fromIndex;
    if (val == NULL) {
        memset(dst, 0, (size_t)count * sizeof(jobject));
        return;
    }
    jclass compType = getArrayCompType(env, a);
    if (compType == NULL)
        return;
    if (!env->isInstanceof(val, compType)) {
        env->throwNew(env->findClass("java/lang/ArrayStoreException"), "%s", val->getTypeName());
        return;
    }
    for (int32_t i = 0; i < count; i++)
        dst[i] = val;
}

jvoid NativeArrays_FillObjectRange(FNIEnv *env, jobjectArray a, jint fromIndex, jint toIndex, jobject val) {
    if (!checkArrayRange(env, a, fromIndex, toIndex)) return;
    fillObjectSlice(env, a, fromIndex, toIndex, val);
}

jvoid NativeArrays_FillObject(FNIEnv *env, jobjectArray a, jobject val) {
    if (a == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    fillObjectSlice(env, a, 0, (jint)a->getLength(), val);
}
