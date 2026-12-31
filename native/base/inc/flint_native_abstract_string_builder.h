
#ifndef __FLINT_NATIVE_ABSTRACT_STRING_BUILDER_H
#define __FLINT_NATIVE_ABSTRACT_STRING_BUILDER_H

#include "flint_native.h"

jobject NativeAbstractStringBuilder_AppendString(FNIEnv *env, jobject obj, jstring str);
jobject NativeAbstractStringBuilder_AppendChars(FNIEnv *env, jobject obj, jcharArray str, jint offset, jint len);
jobject NativeAbstractStringBuilder_AppendChar(FNIEnv *env, jobject obj, jchar c);
jobject NativeAbstractStringBuilder_AppendInt(FNIEnv *env, jobject obj, jint i);
jobject NativeAbstractStringBuilder_AppendLong(FNIEnv *env, jobject obj, jlong l);
jint NativeAbstractStringBuilder_CompareTo(FNIEnv *env, jobject obj, jobject another);
jvoid NativeAbstractStringBuilder_Inflate(FNIEnv *env, jobject obj);
jchar NativeAbstractStringBuilder_CharAt(FNIEnv *env, jobject obj, jint index);
jstring NativeAbstractStringBuilder_Substring(FNIEnv *env, jobject obj, jint start, jint end);
jint NativeAbstractStringBuilder_IndexOf(FNIEnv *env, jobject obj, jstring str);
jint NativeAbstractStringBuilder_LastIndexOf(FNIEnv *env, jobject obj, jstring str);
jvoid NativeAbstractStringBuilder_GetChars(FNIEnv *env, jobject obj, jint srcBegin, jint srcEnd, jcharArray dst, jint dstBegin);

inline constexpr NativeMethod abstractStringBuilderMethods[] = {
    NATIVE_METHOD("append",      "(Ljava/lang/String;)Ljava/lang/AbstractStringBuilder;",                NativeAbstractStringBuilder_AppendString),
    NATIVE_METHOD("append",      "([CII)Ljava/lang/AbstractStringBuilder;",                              NativeAbstractStringBuilder_AppendChars),
    NATIVE_METHOD("append",      "(C)Ljava/lang/AbstractStringBuilder;",                                 NativeAbstractStringBuilder_AppendChar),
    NATIVE_METHOD("append",      "(I)Ljava/lang/AbstractStringBuilder;",                                 NativeAbstractStringBuilder_AppendInt),
    NATIVE_METHOD("append",      "(J)Ljava/lang/AbstractStringBuilder;",                                 NativeAbstractStringBuilder_AppendLong),
    NATIVE_METHOD("compareTo",   "(Ljava/lang/AbstractStringBuilder;)I",                                 NativeAbstractStringBuilder_CompareTo),
    NATIVE_METHOD("inflate",     "()V",                                                                  NativeAbstractStringBuilder_Inflate),
    NATIVE_METHOD("charAt",      "(I)C",                                                                 NativeAbstractStringBuilder_CharAt),
    NATIVE_METHOD("substring",   "(II)Ljava/lang/String;",                                               NativeAbstractStringBuilder_Substring),
    NATIVE_METHOD("indexOf",     "(Ljava/lang/String;)I",                                                NativeAbstractStringBuilder_IndexOf),
    NATIVE_METHOD("lastIndexOf", "(Ljava/lang/String;)I",                                                NativeAbstractStringBuilder_LastIndexOf),
    NATIVE_METHOD("getChars",    "(II[CI)V",                                                             NativeAbstractStringBuilder_GetChars),
};

#endif /* __FLINT_NATIVE_ABSTRACT_STRING_BUILDER_H */
