
#ifndef __FLINT_NATIVE_STRING_H
#define __FLINT_NATIVE_STRING_H

#include "flint_native.h"

jbool NativeString_IsLatin1Bytes(FNIEnv *env, jbyteArray utf8Value, jint offset, jint count);
jbool NativeString_IsLatin1Chars(FNIEnv *env, jcharArray value, jint offset, jint count);
jbyteArray NativeString_DecodeUtf8(FNIEnv *env, jbyteArray utf8Value, jint offset, jint count, jbool isLatin1);
jchar NativeString_CharAt(FNIEnv *env, jstring obj, jint index);
jint NativeString_CodePointAt(FNIEnv *env, jstring obj, jint index);
jbool NativeString_StartsWith(FNIEnv *env, jstring obj, jstring prefix, jint toffset);
jbool NativeString_StartsWith0(FNIEnv *env, jstring obj, jstring prefix);
jint NativeString_IndexOfChar(FNIEnv *env, jstring obj, jint ch);
jint NativeString_IndexOfCharFrom(FNIEnv *env, jstring obj, jint ch, jint fromIndex);
jint NativeString_IndexOfStr(FNIEnv *env, jstring obj, jstring str);
jint NativeString_IndexOfStrFrom(FNIEnv *env, jstring obj, jstring str, jint fromIndex);
jint NativeString_LastIndexOfChar(FNIEnv *env, jstring obj, jint ch);
jint NativeString_LastIndexOfCharFrom(FNIEnv *env, jstring obj, jint ch, jint fromIndex);
jint NativeString_LastIndexOfStr(FNIEnv *env, jstring obj, jstring str);
jint NativeString_LastIndexOfStrFrom(FNIEnv *env, jstring obj, jstring str, jint fromIndex);
jvoid NativeString_GetChars(FNIEnv *env, jstring obj, jint srcBegin, jint srcEnd, jcharArray dst, jint dstBegin);
jbyteArray NativeString_GetBytes(FNIEnv *env, jstring obj);
jcharArray NativeString_ToCharArray(FNIEnv *env, jstring obj);
jbool NativeString_Equals(FNIEnv *env, jstring obj, jobject anObject);
jint NativeString_CompareTo(FNIEnv *env, jstring obj, jstring anotherString);
jint NativeString_CompareToIgnoreCase(FNIEnv *env, jstring obj, jstring str);
jbool NativeString_RegionMatches(FNIEnv *env, jstring obj, jint toffset, jstring other, jint ooffset, jint len);
jbool NativeString_RegionMatchesCI(FNIEnv *env, jstring obj, jbool ignoreCase, jint toffset, jstring other, jint ooffset, jint len);
jint NativeString_HashCode(FNIEnv *env, jstring obj);
jstring NativeString_Intern(FNIEnv *env, jstring str);

inline constexpr NativeMethod stringMethods[] = {
    NATIVE_METHOD("isLatin1",            "([BII)Z",                   NativeString_IsLatin1Bytes),
    NATIVE_METHOD("isLatin1",            "([CII)Z",                   NativeString_IsLatin1Chars),
    NATIVE_METHOD("decodeUtf8",          "([BIIZ)[B",                 NativeString_DecodeUtf8),
    NATIVE_METHOD("charAt",              "(I)C",                      NativeString_CharAt),
    NATIVE_METHOD("codePointAt",         "(I)I",                      NativeString_CodePointAt),
    NATIVE_METHOD("startsWith",          "(Ljava/lang/String;I)Z",    NativeString_StartsWith),
    NATIVE_METHOD("startsWith",          "(Ljava/lang/String;)Z",     NativeString_StartsWith0),
    NATIVE_METHOD("indexOf",             "(I)I",                      NativeString_IndexOfChar),
    NATIVE_METHOD("indexOf",             "(II)I",                     NativeString_IndexOfCharFrom),
    NATIVE_METHOD("indexOf",             "(Ljava/lang/String;)I",     NativeString_IndexOfStr),
    NATIVE_METHOD("indexOf",             "(Ljava/lang/String;I)I",    NativeString_IndexOfStrFrom),
    NATIVE_METHOD("lastIndexOf",         "(I)I",                      NativeString_LastIndexOfChar),
    NATIVE_METHOD("lastIndexOf",         "(II)I",                     NativeString_LastIndexOfCharFrom),
    NATIVE_METHOD("lastIndexOf",         "(Ljava/lang/String;)I",     NativeString_LastIndexOfStr),
    NATIVE_METHOD("lastIndexOf",         "(Ljava/lang/String;I)I",    NativeString_LastIndexOfStrFrom),
    NATIVE_METHOD("getChars",            "(II[CI)V",                  NativeString_GetChars),
    NATIVE_METHOD("getBytes",            "()[B",                      NativeString_GetBytes),
    NATIVE_METHOD("toCharArray",         "()[C",                      NativeString_ToCharArray),
    NATIVE_METHOD("equals",              "(Ljava/lang/Object;)Z",     NativeString_Equals),
    NATIVE_METHOD("compareTo",           "(Ljava/lang/String;)I",     NativeString_CompareTo),
    NATIVE_METHOD("compareToIgnoreCase", "(Ljava/lang/String;)I",     NativeString_CompareToIgnoreCase),
    NATIVE_METHOD("regionMatches",       "(ILjava/lang/String;II)Z",  NativeString_RegionMatches),
    NATIVE_METHOD("regionMatches",       "(ZILjava/lang/String;II)Z", NativeString_RegionMatchesCI),
    NATIVE_METHOD("hashCode",            "()I",                       NativeString_HashCode),
    NATIVE_METHOD("intern",              "()Ljava/lang/String;",      NativeString_Intern),
};

#endif /* __FLINT_NATIVE_STRING_H */
