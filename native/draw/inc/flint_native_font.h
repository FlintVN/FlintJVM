#ifndef __FLINT_NATIVE_FONT_H
#define __FLINT_NATIVE_FONT_H

#include "flint_native.h"

jobject NativeFont_MeasureChar(FNIEnv *env, jobject font, jchar c);
jobject NativeFont_MeasureString(FNIEnv *env, jobject font, jstring str);
jint NativeFont_MeasureCharWidth(FNIEnv *env, jobject font, jchar c);
jint NativeFont_MeasureStringWidth(FNIEnv *env, jobject font, jstring str);
jint NativeFont_MeasureCharHeight(FNIEnv *env, jobject font, jchar c);
jint NativeFont_MeasureStringHeight(FNIEnv *env, jobject font, jstring str);

inline constexpr NativeMethod fontMethods[] = {
    NATIVE_METHOD("measure",       "(C)Lflint/drawing/Size;",                  NativeFont_MeasureChar),
    NATIVE_METHOD("measure",       "(Ljava/lang/String;)Lflint/drawing/Size;", NativeFont_MeasureString),
    NATIVE_METHOD("measureWidth",  "(C)I",                                     NativeFont_MeasureCharWidth),
    NATIVE_METHOD("measureWidth",  "(Ljava/lang/String;)I",                    NativeFont_MeasureStringWidth),
    NATIVE_METHOD("measureHeight", "(C)I",                                     NativeFont_MeasureCharHeight),
    NATIVE_METHOD("measureHeight", "(Ljava/lang/String;)I",                    NativeFont_MeasureStringHeight),
};

#endif /* __FLINT_NATIVE_FONT_H */
