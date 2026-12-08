#ifndef __FLINT_NATIVE_GRAPHICS_H
#define __FLINT_NATIVE_GRAPHICS_H

#include "flint_native.h"

jbool NativeGraphics_IsVisible(FNIEnv *env, jobject obj, jint x, jint y, jint w, jint h);
jvoid NativeGraphics_SetClip0(FNIEnv *env, jobject obj, jint x, jint y, jint w, jint h, jint mode);

inline constexpr NativeMethod graphicsMethods[] = {
    NATIVE_METHOD("isVisible", "(IIII)Z",  NativeGraphics_IsVisible),
    NATIVE_METHOD("setClip0",  "(IIIII)V", NativeGraphics_SetClip0),
};

#endif /* __FLINT_NATIVE_GRAPHICS_H */
