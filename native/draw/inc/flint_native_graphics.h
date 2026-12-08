#ifndef __FLINT_NATIVE_GRAPHICS_H
#define __FLINT_NATIVE_GRAPHICS_H

#include "flint_native.h"

jbool NativeGraphics_IsVisible(FNIEnv *env, jobject obj, jint x, jint y, jint w, jint h);
jvoid NativeGraphics_SetClip0(FNIEnv *env, jobject obj, jint x, jint y, jint w, jint h, jint mode);
jobject NativeGraphics_MeasureChar(FNIEnv *env, jchar c, jobject font);
jobject NativeGraphics_MeasureString(FNIEnv *env, jstring str, jobject font);
jint NativeGraphics_MeasureCharWidth(FNIEnv *env, jchar c, jobject font);
jint NativeGraphics_MeasureStringWidth(FNIEnv *env, jstring str, jobject font);
jint NativeGraphics_MeasureCharHeight(FNIEnv *env, jchar c, jobject font);
jint NativeGraphics_MeasureStringHeight(FNIEnv *env, jstring str, jobject font);

inline constexpr NativeMethod graphicsMethods[] = {
    NATIVE_METHOD("isVisible",           "(IIII)Z",                                                      NativeGraphics_IsVisible),
    NATIVE_METHOD("setClip0",            "(IIIII)V",                                                     NativeGraphics_SetClip0),
    NATIVE_METHOD("measureChar",         "(CLflint/drawing/Font;)Lflint/drawing/Size;",                  NativeGraphics_MeasureChar),
    NATIVE_METHOD("measureString",       "(Ljava/lang/String;Lflint/drawing/Font;)Lflint/drawing/Size;", NativeGraphics_MeasureString),
    NATIVE_METHOD("measureCharWidth",    "(CLflint/drawing/Font;)I",                                     NativeGraphics_MeasureCharWidth),
    NATIVE_METHOD("measureStringWidth",  "(Ljava/lang/String;Lflint/drawing/Font;)I",                    NativeGraphics_MeasureStringWidth),
    NATIVE_METHOD("measureCharHeight",   "(CLflint/drawing/Font;)I",                                     NativeGraphics_MeasureCharHeight),
    NATIVE_METHOD("measureStringHeight", "(Ljava/lang/String;Lflint/drawing/Font;)I",                    NativeGraphics_MeasureStringHeight),
};

#endif /* __FLINT_NATIVE_GRAPHICS_H */
