#ifndef __FLINT_NATIVE_FONT_H
#define __FLINT_NATIVE_FONT_H

#include "flint_native.h"

jobject NativeFont_MeasureChar(FNIEnv *env, jobject font, jchar c);
jobject NativeFont_MeasureString0(FNIEnv *env, jobject font, jstring str);
jobject NativeFont_MeasureString1(FNIEnv *env, jobject font, jstring str, jint beginIndex, jint endIndex);

jint NativeFont_MeasureCharWidth(FNIEnv *env, jobject font, jchar c);
jint NativeFont_MeasureStringWidth0(FNIEnv *env, jobject font, jstring str);
jint NativeFont_MeasureStringWidth1(FNIEnv *env, jobject font, jstring str, jint beginIndex, jint endIndex);

jint NativeFont_MeasureCharHeight(FNIEnv *env, jobject font, jchar c);
jint NativeFont_MeasureStringHeight0(FNIEnv *env, jobject font, jstring str);
jint NativeFont_MeasureStringHeight1(FNIEnv *env, jobject font, jstring str, jint beginIndex, jint endIndex);

inline constexpr NativeMethod fontMethods[] = {
    NATIVE_METHOD("measure",       "(C)Lflint/drawing/Size;",                    NativeFont_MeasureChar),
    NATIVE_METHOD("measure",       "(Ljava/lang/String;)Lflint/drawing/Size;",   NativeFont_MeasureString0),
    NATIVE_METHOD("measure",       "(Ljava/lang/String;II)Lflint/drawing/Size;", NativeFont_MeasureString1),

    NATIVE_METHOD("measureWidth",  "(C)I",                                       NativeFont_MeasureCharWidth),
    NATIVE_METHOD("measureWidth",  "(Ljava/lang/String;)I",                      NativeFont_MeasureStringWidth0),
    NATIVE_METHOD("measureWidth",  "(Ljava/lang/String;II)I",                    NativeFont_MeasureStringWidth1),

    NATIVE_METHOD("measureHeight", "(C)I",                                       NativeFont_MeasureCharHeight),
    NATIVE_METHOD("measureHeight", "(Ljava/lang/String;)I",                      NativeFont_MeasureStringHeight0),
    NATIVE_METHOD("measureHeight", "(Ljava/lang/String;II)I",                    NativeFont_MeasureStringHeight1),
};

#endif /* __FLINT_NATIVE_FONT_H */
