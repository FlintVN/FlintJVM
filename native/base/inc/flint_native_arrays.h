
#ifndef __FLINT_NATIVE_ARRAYS_H
#define __FLINT_NATIVE_ARRAYS_H

#include "flint_native.h"

jvoid NativeArrays_FillLong(FNIEnv *env, jlongArray a, jlong val);
jvoid NativeArrays_FillLongRange(FNIEnv *env, jlongArray a, jint fromIndex, jint toIndex, jlong val);
jvoid NativeArrays_FillInt(FNIEnv *env, jintArray a, jint val);
jvoid NativeArrays_FillIntRange(FNIEnv *env, jintArray a, jint fromIndex, jint toIndex, jint val);
jvoid NativeArrays_FillShort(FNIEnv *env, jshortArray a, jshort val);
jvoid NativeArrays_FillShortRange(FNIEnv *env, jshortArray a, jint fromIndex, jint toIndex, jshort val);
jvoid NativeArrays_FillChar(FNIEnv *env, jcharArray a, jchar val);
jvoid NativeArrays_FillCharRange(FNIEnv *env, jcharArray a, jint fromIndex, jint toIndex, jchar val);
jvoid NativeArrays_FillByte(FNIEnv *env, jbyteArray a, jbyte val);
jvoid NativeArrays_FillByteRange(FNIEnv *env, jbyteArray a, jint fromIndex, jint toIndex, jbyte val);
jvoid NativeArrays_FillBool(FNIEnv *env, jboolArray a, jbool val);
jvoid NativeArrays_FillBoolRange(FNIEnv *env, jboolArray a, jint fromIndex, jint toIndex, jbool val);
jvoid NativeArrays_FillDouble(FNIEnv *env, jdoubleArray a, jdouble val);
jvoid NativeArrays_FillDoubleRange(FNIEnv *env, jdoubleArray a, jint fromIndex, jint toIndex, jdouble val);
jvoid NativeArrays_FillFloat(FNIEnv *env, jfloatArray a, jfloat val);
jvoid NativeArrays_FillFloatRange(FNIEnv *env, jfloatArray a, jint fromIndex, jint toIndex, jfloat val);
jvoid NativeArrays_FillObject(FNIEnv *env, jobjectArray a, jobject val);
jvoid NativeArrays_FillObjectRange(FNIEnv *env, jobjectArray a, jint fromIndex, jint toIndex, jobject val);

inline constexpr NativeMethod arraysMethods[] = {
    NATIVE_METHOD("fill", "([JJ)V",                                    NativeArrays_FillLong),
    NATIVE_METHOD("fill", "([JIIJ)V",                                  NativeArrays_FillLongRange),
    NATIVE_METHOD("fill", "([II)V",                                    NativeArrays_FillInt),
    NATIVE_METHOD("fill", "([IIII)V",                                  NativeArrays_FillIntRange),
    NATIVE_METHOD("fill", "([SS)V",                                    NativeArrays_FillShort),
    NATIVE_METHOD("fill", "([SIIS)V",                                  NativeArrays_FillShortRange),
    NATIVE_METHOD("fill", "([CC)V",                                    NativeArrays_FillChar),
    NATIVE_METHOD("fill", "([CIIC)V",                                  NativeArrays_FillCharRange),
    NATIVE_METHOD("fill", "([BB)V",                                    NativeArrays_FillByte),
    NATIVE_METHOD("fill", "([BIIB)V",                                  NativeArrays_FillByteRange),
    NATIVE_METHOD("fill", "([ZZ)V",                                    NativeArrays_FillBool),
    NATIVE_METHOD("fill", "([ZIIZ)V",                                  NativeArrays_FillBoolRange),
    NATIVE_METHOD("fill", "([DD)V",                                    NativeArrays_FillDouble),
    NATIVE_METHOD("fill", "([DIID)V",                                  NativeArrays_FillDoubleRange),
    NATIVE_METHOD("fill", "([FF)V",                                    NativeArrays_FillFloat),
    NATIVE_METHOD("fill", "([FIIF)V",                                  NativeArrays_FillFloatRange),
    NATIVE_METHOD("fill", "([Ljava/lang/Object;Ljava/lang/Object;)V",  NativeArrays_FillObject),
    NATIVE_METHOD("fill", "([Ljava/lang/Object;IILjava/lang/Object;)V", NativeArrays_FillObjectRange),
};

#endif /* __FLINT_NATIVE_ARRAYS_H */
