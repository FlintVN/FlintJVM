
#include "flint_java_string.h"
#include "flint_array_object.h"
#include "flint_execution.h"
#include "flint_rgb565_gfx.h"
#include "flint_gfx_hooks.h"
#include "flint_native_rgb565_graphics.h"

typedef class : public JObject {
public:
    int32_t getX() { return getFieldByIndex(0)->getInt32(); }
    int32_t getY() { return getFieldByIndex(1)->getInt32(); }
    int32_t getW() { return getFieldByIndex(2)->getInt32(); }
    int32_t getH() { return getFieldByIndex(3)->getInt32(); }
    int32_t getClipX1() { return getFieldByIndex(4)->getInt32(); }
    int32_t getClipY1() { return getFieldByIndex(5)->getInt32(); }
    int32_t getClipX2() { return getClipX1() + getFieldByIndex(6)->getInt32() - 1; }
    int32_t getClipY2() { return getClipY1() + getFieldByIndex(7)->getInt32() - 1; }
    uint8_t *getData() { return (uint8_t *)((jbyteArray)getFieldByIndex(8)->getObj())->getData(); }
} *JRgb565Gfx;

class Rgb565GfxInitHelper : public Rgb565Gfx {
public:
    Rgb565GfxInitHelper(JRgb565Gfx jgfx) : Rgb565Gfx(
        jgfx->getW(),
        jgfx->getH(),
        jgfx->getClipX1(),
        jgfx->getClipY1(),
        jgfx->getClipX2(),
        jgfx->getClipY2(),
        jgfx->getData()
    ) {

    }
};

static inline __attribute__((always_inline)) uint32_t colorRgb565(uint32_t rgb888) {
    return __builtin_bswap16(((rgb888 >> 8) & 0xF800) | ((rgb888 >> 5) & 0x07E0) | ((rgb888 >> 3) & 0x1F)) | (rgb888 & 0xFF000000);
}

jvoid NativeRgb565Graphics_Clear1(FNIEnv *env, jobject obj) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    g.clear(0);
}

jvoid NativeRgb565Graphics_Clear2(FNIEnv *env, jobject obj, jint c) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    g.clear(color);
}

jvoid NativeRgb565Graphics_Clear3(FNIEnv *env, jobject obj, jint x, jint y, jint w, jint h) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    if ((x | y) == 0 && w == g.width && h == g.height)
        g.clear(0);
    else
        g.clear(0, x, y, w, h);
}

jvoid NativeRgb565Graphics_Clear4(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    if ((x | y) == 0 && w == g.width && h == g.height)
        g.clear(color);
    else
        g.clear(color, x, y, w, h);
}

jvoid NativeRgb565Graphics_DrawLine(FNIEnv *env, jobject obj, jint c, jint x1, jint y1, jint x2, jint y2) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    g.drawLine(color, x1 + ox, y1 + oy, x2 + ox, y2 + oy);
}

jvoid NativeRgb565Graphics_DrawRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    g.drawRect(color, x + ox, y + oy, w, h);
}

jvoid NativeRgb565Graphics_FillRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    g.fillRect(color, x + ox, y + oy, w, h);
}

jvoid NativeRgb565Graphics_DrawRoundRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jint r1, jint r2, jint r3, jint r4) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    if (r1 < 0) r1 = 0;
    if (r2 < 0) r2 = 0;
    if (r3 < 0) r3 = 0;
    if (r4 < 0) r4 = 0;
    if (!r1 && !r2 && !r3 && !r4)
        g.fillRect(color, x + ox, y + oy, w, h);
    else
        g.drawRoundRect(color, x + ox, y + oy, w, h, r1, r2, r3, r4);
}

jvoid NativeRgb565Graphics_FillRoundRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jint r1, jint r2, jint r3, jint r4) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    if (r1 < 0) r1 = 0;
    if (r2 < 0) r2 = 0;
    if (r3 < 0) r3 = 0;
    if (r4 < 0) r4 = 0;
    if (!r1 && !r2 && !r3 && !r4)
        g.fillRect(color, x + ox, y + oy, w, h);
    else
        g.fillRoundRect(color, x + ox, y + oy, w, h, r1, r2, r3, r4);
}

jvoid NativeRgb565Graphics_DrawEllipse(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    g.drawEllipse(color, x + ox, y + oy, w, h);
}

jvoid NativeRgb565Graphics_FillEllipse(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    g.fillEllipse(color, x + ox, y + oy, w, h);
}

jvoid NativeRgb565Graphics_DrawArc(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jfloat startAngle, jfloat sweepAngle) {
    // TODO
}

jvoid NativeRgb565Graphics_FillArc(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jfloat startAngle, jfloat sweepAngle) {
    // TODO
}

jvoid NativeRgb565Graphics_DrawPolygon(FNIEnv *env, jobject obj, jint c, jobject points) {
    // TODO
}

jvoid NativeRgb565Graphics_FillPolygon(FNIEnv *env, jobject obj, jint c, jobject points) {
    // TODO
}

jvoid NativeRgb565Graphics_DrawChar(FNIEnv *env, jobject obj, jchar ch, jobject font, jint c, jint x, jint y) {
    if (font == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "font cannot be null");
        return;
    }
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    g.drawChar((uint32_t)ch, f, color, x + ox, y + oy);
}

jvoid NativeRgb565Graphics_DrawString(FNIEnv *env, jobject obj, jstring str, jobject font, jint c, jint x, jint y) {
    if (str == NULL) return;
    if (font == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "font cannot be null");
        return;
    }
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    jint color = colorRgb565(c);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    if (str->getCoder() == 0)
        g.drawLatin1((uint8_t *)str->getAscii(), str->getLength(), f, color, x + ox, y + oy);
    else
        g.drawUTF16((uint8_t *)str->getAscii(), str->getLength(), f, color, x + ox, y + oy);
}

jvoid NativeRgb565Graphics_DrawImage1(FNIEnv *env, jobject obj, jobject img, jint x, jint y) {
    if (img == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "img cannot be null");
        return;
    }
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jbool hasAlpha = img->getFieldByIndex(0)->getInt32();
    jint imgw = img->getFieldByIndex(1)->getInt32();
    jint imgh = img->getFieldByIndex(2)->getInt32();
    int8_t *data = ((jbyteArray)img->getFieldByIndex(3)->getObj())->getData();
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    Image cimg(hasAlpha, imgw, imgh, data);
    g.drawImage(&cimg, x + ox, y + oy);
}

jvoid NativeRgb565Graphics_DrawImage2(FNIEnv *env, jobject obj, jobject img, jint x, jint y, jint w, jint h) {
    if (img == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "img cannot be null");
        return;
    }
    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jbool hasAlpha = img->getFieldByIndex(0)->getInt32();
    jint imgw = img->getFieldByIndex(1)->getInt32();
    jint imgh = img->getFieldByIndex(2)->getInt32();
    int8_t *data = ((jbyteArray)img->getFieldByIndex(3)->getObj())->getData();
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    Image cimg(hasAlpha, imgw, imgh, data);
    g.drawImage(&cimg, x + ox, y + oy, w, h);
}

jvoid NativeRgb565Graphics_DrawRgb(FNIEnv *env, jobject obj, jintArray rgb, jint offset, jint scanlength, jint x, jint y, jint width, jint height, jbool processAlpha) {
    if (rgb == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "rgb array cannot be null");
        return;
    }
    if (width <= 0 || height <= 0) return;

    int64_t lastRow = (int64_t)(height - 1) * scanlength;
    int64_t minIdx = (int64_t)offset + (lastRow < 0 ? lastRow : 0);
    int64_t maxIdx = (int64_t)offset + (lastRow > 0 ? lastRow : 0) + width - 1;
    if (minIdx < 0 || maxIdx >= (int64_t)rgb->getLength()) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "The requested access exceeds the bounds of rgb array");
        return;
    }

    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    uint32_t *pixels = &((uint32_t *)rgb->getData())[offset];
    g.drawRgb(pixels, scanlength, x + ox, y + oy, width, height, processAlpha);
}

jvoid NativeRgb565Graphics_DrawRegion(FNIEnv *env, jobject obj, jobject src, jint sx, jint sy, jint sw, jint sh, jint transform, jint dx, jint dy) {
    if (src == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "src cannot be null");
        return;
    }
    if (transform < 0 || transform > 7) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "Invalid transform");
        return;
    }
    jbyteArray srcData = (jbyteArray)src->getFieldByIndex(3)->getObj();
    if (srcData == (jbyteArray)obj->getFieldByIndex(8)->getObj()) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "src is the same image as the destination of this Graphics object");
        return;
    }
    jbool hasAlpha = src->getFieldByIndex(0)->getInt32();
    jint imgw = src->getFieldByIndex(1)->getInt32();
    jint imgh = src->getFieldByIndex(2)->getInt32();
    if (sw < 0 || sh < 0 || sx < 0 || sy < 0 || sx > imgw - sw || sy > imgh - sh) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "The source region exceeds the bounds of the source image");
        return;
    }
    if (sw == 0 || sh == 0) return;

    Rgb565GfxInitHelper g((JRgb565Gfx)obj);
    jint ox = ((JRgb565Gfx)obj)->getX();
    jint oy = ((JRgb565Gfx)obj)->getY();
    Image cimg(hasAlpha, imgw, imgh, srcData->getData());
    g.drawRegion(&cimg, sx, sy, sw, sh, (uint8_t)transform, dx + ox, dy + oy);
}

/* ---- ARGB8888 ---- */
typedef class : public JObject {
public:
    int32_t getX() { return getFieldByIndex(0)->getInt32(); }
    int32_t getY() { return getFieldByIndex(1)->getInt32(); }
    int32_t getW() { return getFieldByIndex(2)->getInt32(); }
    int32_t getH() { return getFieldByIndex(3)->getInt32(); }
    int32_t getClipX1() { return getFieldByIndex(4)->getInt32(); }
    int32_t getClipY1() { return getFieldByIndex(5)->getInt32(); }
    int32_t getClipX2() { return getClipX1() + getFieldByIndex(6)->getInt32() - 1; }
    int32_t getClipY2() { return getClipY1() + getFieldByIndex(7)->getInt32() - 1; }
    uint8_t *getData() { return (uint8_t *)((jbyteArray)getFieldByIndex(8)->getObj())->getData(); }
} *JArgb8888Gfx;

static inline uint8_t *flintGfxMapSurface(FNIEnv *env, void *graphics, uint8_t *javaData, int32_t width, int32_t height) {
    if (!FlintGfxGetHooks) return javaData;
    FlintGfxHooks *hooks = FlintGfxGetHooks();
    if (hooks != NULL && hooks->mapSurface != NULL) {
        void *mapped = hooks->mapSurface((void *)((FExec *)env)->getFlint(), graphics, javaData, width, height);
        if (mapped != NULL) return (uint8_t *)mapped;
    }
    return javaData;
}

static inline bool flintGfxHookClear(FNIEnv *env, jobject obj, uint32_t color, bool hasColor,
                                     int32_t x, int32_t y, int32_t w, int32_t h, bool hasRect) {
    if (!FlintGfxGetHooks) return false;
    FlintGfxHooks *hooks = FlintGfxGetHooks();
    return hooks != NULL && hooks->clear != NULL &&
           hooks->clear((void *)((FExec *)env)->getFlint(), (void *)obj, color, hasColor, x, y, w, h, hasRect);
}

static inline bool flintGfxHookFillRect(FNIEnv *env, jobject obj, uint32_t color,
                                        int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!FlintGfxGetHooks) return false;
    FlintGfxHooks *hooks = FlintGfxGetHooks();
    return hooks != NULL && hooks->fillRect != NULL &&
           hooks->fillRect((void *)((FExec *)env)->getFlint(), (void *)obj, color, x, y, w, h);
}

static inline bool flintGfxHookGeometry(FNIEnv *env, jobject obj, int32_t op, uint32_t color,
                                        int32_t x, int32_t y, int32_t w, int32_t h,
                                        int32_t r1 = 0, int32_t r2 = 0, int32_t r3 = 0, int32_t r4 = 0,
                                        float startAngle = 0, float sweepAngle = 0,
                                        const void *points = NULL, int32_t pointCount = 0) {
    if (!FlintGfxGetHooks) return false;
    FlintGfxHooks *hooks = FlintGfxGetHooks();
    return hooks != NULL && hooks->geometry != NULL &&
           hooks->geometry((void *)((FExec *)env)->getFlint(), (void *)obj, op, color,
                           x, y, w, h, r1, r2, r3, r4, startAngle, sweepAngle,
                           points, pointCount);
}

class Argb8888GfxInitHelper : public Argb8888Gfx {
public:
    Argb8888GfxInitHelper(JArgb8888Gfx jgfx, FNIEnv *env) : Argb8888Gfx(
        jgfx->getW(),
        jgfx->getH(),
        jgfx->getClipX1(),
        jgfx->getClipY1(),
        jgfx->getClipX2(),
        jgfx->getClipY2(),
        flintGfxMapSurface(env, (void *)jgfx, jgfx->getData(), jgfx->getW(), jgfx->getH())
    ) {

    }
};

static inline __attribute__((always_inline)) uint32_t colorArgb8888(uint32_t rgb888) {
    return rgb888;
}

jvoid NativeArgb8888Graphics_Clear1(FNIEnv *env, jobject obj) {
    if (flintGfxHookClear(env, obj, 0, false, 0, 0, 0, 0, false)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    g.clear(0);
}

jvoid NativeArgb8888Graphics_Clear2(FNIEnv *env, jobject obj, jint c) {
    if (flintGfxHookClear(env, obj, (uint32_t)c, true, 0, 0, 0, 0, false)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    g.clear(color);
}

jvoid NativeArgb8888Graphics_Clear3(FNIEnv *env, jobject obj, jint x, jint y, jint w, jint h) {
    if (flintGfxHookClear(env, obj, 0, false, x, y, w, h, true)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    if ((x | y) == 0 && w == g.width && h == g.height)
        g.clear(0);
    else
        g.clear(0, x, y, w, h);
}

jvoid NativeArgb8888Graphics_Clear4(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    if (flintGfxHookClear(env, obj, (uint32_t)c, true, x, y, w, h, true)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    if ((x | y) == 0 && w == g.width && h == g.height)
        g.clear(color);
    else
        g.clear(color, x, y, w, h);
}

jvoid NativeArgb8888Graphics_DrawLine(FNIEnv *env, jobject obj, jint c, jint x1, jint y1, jint x2, jint y2) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_DRAW_LINE, (uint32_t)c, x1, y1, x2, y2)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    g.drawLine(color, x1 + ox, y1 + oy, x2 + ox, y2 + oy);
}

jvoid NativeArgb8888Graphics_DrawRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_DRAW_RECT, (uint32_t)c, x, y, w, h)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    g.drawRect(color, x + ox, y + oy, w, h);
}

jvoid NativeArgb8888Graphics_FillRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    if (flintGfxHookFillRect(env, obj, (uint32_t)c, x, y, w, h)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    g.fillRect(color, x + ox, y + oy, w, h);
}

jvoid NativeArgb8888Graphics_DrawRoundRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jint r1, jint r2, jint r3, jint r4) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_DRAW_ROUND_RECT, (uint32_t)c, x, y, w, h, r1, r2, r3, r4)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    if (r1 < 0) r1 = 0;
    if (r2 < 0) r2 = 0;
    if (r3 < 0) r3 = 0;
    if (r4 < 0) r4 = 0;
    if (!r1 && !r2 && !r3 && !r4)
        g.fillRect(color, x + ox, y + oy, w, h);
    else
        g.drawRoundRect(color, x + ox, y + oy, w, h, r1, r2, r3, r4);
}

jvoid NativeArgb8888Graphics_FillRoundRect(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jint r1, jint r2, jint r3, jint r4) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_FILL_ROUND_RECT, (uint32_t)c, x, y, w, h, r1, r2, r3, r4)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    if (r1 < 0) r1 = 0;
    if (r2 < 0) r2 = 0;
    if (r3 < 0) r3 = 0;
    if (r4 < 0) r4 = 0;
    if (!r1 && !r2 && !r3 && !r4)
        g.fillRect(color, x + ox, y + oy, w, h);
    else
        g.fillRoundRect(color, x + ox, y + oy, w, h, r1, r2, r3, r4);
}

jvoid NativeArgb8888Graphics_DrawEllipse(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_DRAW_ELLIPSE, (uint32_t)c, x, y, w, h)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    g.drawEllipse(color, x + ox, y + oy, w, h);
}

jvoid NativeArgb8888Graphics_FillEllipse(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_FILL_ELLIPSE, (uint32_t)c, x, y, w, h)) return;
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    g.fillEllipse(color, x + ox, y + oy, w, h);
}

jvoid NativeArgb8888Graphics_DrawArc(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jfloat startAngle, jfloat sweepAngle) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_DRAW_ARC, (uint32_t)c, x, y, w, h,
                             0, 0, 0, 0, startAngle, sweepAngle)) return;
}

jvoid NativeArgb8888Graphics_FillArc(FNIEnv *env, jobject obj, jint c, jint x, jint y, jint w, jint h, jfloat startAngle, jfloat sweepAngle) {
    if (flintGfxHookGeometry(env, obj, FLINT_GFX_OP_FILL_ARC, (uint32_t)c, x, y, w, h,
                             0, 0, 0, 0, startAngle, sweepAngle)) return;
}

jvoid NativeArgb8888Graphics_DrawPolygon(FNIEnv *env, jobject obj, jint c, jobject points) {
    if (points != NULL &&
        flintGfxHookGeometry(env, obj, FLINT_GFX_OP_DRAW_POLYGON, (uint32_t)c, 0, 0, 0, 0,
                             0, 0, 0, 0, 0, 0, points, ((JObjectArray *)points)->getLength()))
        return;
}

jvoid NativeArgb8888Graphics_FillPolygon(FNIEnv *env, jobject obj, jint c, jobject points) {
    if (points != NULL &&
        flintGfxHookGeometry(env, obj, FLINT_GFX_OP_FILL_POLYGON, (uint32_t)c, 0, 0, 0, 0,
                             0, 0, 0, 0, 0, 0, points, ((JObjectArray *)points)->getLength()))
        return;
}

jvoid NativeArgb8888Graphics_DrawChar(FNIEnv *env, jobject obj, jchar ch, jobject font, jint c, jint x, jint y) {
    if (font == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "font cannot be null");
        return;
    }
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    g.drawChar((uint32_t)ch, f, color, x + ox, y + oy);
}

jvoid NativeArgb8888Graphics_DrawString(FNIEnv *env, jobject obj, jstring str, jobject font, jint c, jint x, jint y) {
    if (str == NULL) return;
    if (font == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "font cannot be null");
        return;
    }
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    jint color = colorArgb8888(c);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    if (str->getCoder() == 0)
        g.drawLatin1((uint8_t *)str->getAscii(), str->getLength(), f, color, x + ox, y + oy);
    else
        g.drawUTF16((uint8_t *)str->getAscii(), str->getLength(), f, color, x + ox, y + oy);
}

jvoid NativeArgb8888Graphics_DrawImage1(FNIEnv *env, jobject obj, jobject img, jint x, jint y) {
    if (img == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "img cannot be null");
        return;
    }
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jbool hasAlpha = img->getFieldByIndex(0)->getInt32();
    jint imgw = img->getFieldByIndex(1)->getInt32();
    jint imgh = img->getFieldByIndex(2)->getInt32();
    int8_t *data = ((jbyteArray)img->getFieldByIndex(3)->getObj())->getData();
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    Image cimg(hasAlpha, imgw, imgh, data);
    g.drawImage(&cimg, x + ox, y + oy);
}

jvoid NativeArgb8888Graphics_DrawImage2(FNIEnv *env, jobject obj, jobject img, jint x, jint y, jint w, jint h) {
    if (img == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "img cannot be null");
        return;
    }
    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jbool hasAlpha = img->getFieldByIndex(0)->getInt32();
    jint imgw = img->getFieldByIndex(1)->getInt32();
    jint imgh = img->getFieldByIndex(2)->getInt32();
    int8_t *data = ((jbyteArray)img->getFieldByIndex(3)->getObj())->getData();
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    Image cimg(hasAlpha, imgw, imgh, data);
    g.drawImage(&cimg, x + ox, y + oy, w, h);
}

jvoid NativeArgb8888Graphics_DrawRgb(FNIEnv *env, jobject obj, jintArray rgb, jint offset, jint scanlength, jint x, jint y, jint width, jint height, jbool processAlpha) {
    if (rgb == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "rgb array cannot be null");
        return;
    }
    if (width <= 0 || height <= 0) return;

    int64_t lastRow = (int64_t)(height - 1) * scanlength;
    int64_t minIdx = (int64_t)offset + (lastRow < 0 ? lastRow : 0);
    int64_t maxIdx = (int64_t)offset + (lastRow > 0 ? lastRow : 0) + width - 1;
    if (minIdx < 0 || maxIdx >= (int64_t)rgb->getLength()) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "The requested access exceeds the bounds of rgb array");
        return;
    }

    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    uint32_t *pixels = &((uint32_t *)rgb->getData())[offset];
    g.drawRgb(pixels, scanlength, x + ox, y + oy, width, height, processAlpha);
}

jvoid NativeArgb8888Graphics_DrawRegion(FNIEnv *env, jobject obj, jobject src, jint sx, jint sy, jint sw, jint sh, jint transform, jint dx, jint dy) {
    if (src == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "src cannot be null");
        return;
    }
    if (transform < 0 || transform > 7) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "Invalid transform");
        return;
    }
    jbyteArray srcData = (jbyteArray)src->getFieldByIndex(3)->getObj();
    if (srcData == (jbyteArray)obj->getFieldByIndex(8)->getObj()) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "src is the same image as the destination of this Graphics object");
        return;
    }
    jbool hasAlpha = src->getFieldByIndex(0)->getInt32();
    jint imgw = src->getFieldByIndex(1)->getInt32();
    jint imgh = src->getFieldByIndex(2)->getInt32();
    if (sw < 0 || sh < 0 || sx < 0 || sy < 0 || sx > imgw - sw || sy > imgh - sh) {
        env->throwNew(env->findClass("java/lang/IllegalArgumentException"), "The source region exceeds the bounds of the source image");
        return;
    }
    if (sw == 0 || sh == 0) return;

    Argb8888GfxInitHelper g((JArgb8888Gfx)obj, env);
    jint ox = ((JArgb8888Gfx)obj)->getX();
    jint oy = ((JArgb8888Gfx)obj)->getY();
    Image cimg(hasAlpha, imgw, imgh, srcData->getData());
    g.drawRegion(&cimg, sx, sy, sw, sh, (uint8_t)transform, dx + ox, dy + oy);
}
