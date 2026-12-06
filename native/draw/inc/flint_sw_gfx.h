#ifndef __FLINT_SW_GFX_H
#define __FLINT_SW_GFX_H

#include <stdint.h>
#include <string.h>
#include "flint_gfx_common.h"

/*
 * Software rasterizer pixel traits.  The geometry is shared; only the pixel
 * primitives below differ between the RGB565 and ARGB8888 surfaces.
 *
 * Colors reaching the rasterizer are already in storage order:
 *   RGB565   : big-endian 565 value with the API alpha byte kept in bits 24..31
 *   ARGB8888 : 0xAARRGGBB
 * The API alpha is mapped to 0..32 (opaque == 32) before blending.
 */
struct Rgb565Traits {
    using Pixel = uint16_t;
    static constexpr uint8_t ALPHA_OPAQUE = 0x20;

    static inline __attribute__((always_inline)) Pixel opaque(uint32_t stored) {
        return (Pixel)stored;
    }

    static inline __attribute__((always_inline)) Pixel fromArgb(uint32_t rgb) {
        return (Pixel)__builtin_bswap16(((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x1F));
    }

    static inline __attribute__((always_inline)) uint32_t blendColor(uint32_t stored) {
        uint32_t fg = __builtin_bswap16((uint16_t)stored);
        return (fg | (fg << 16)) & 0x07E0F81F;
    }

    static inline __attribute__((always_inline)) uint32_t blendColorFromPixel(Pixel p) {
        uint32_t fg = __builtin_bswap16(p);
        return (fg | (fg << 16)) & 0x07E0F81F;
    }

    static inline __attribute__((always_inline)) void blend(Pixel *p, uint8_t alpha, uint32_t fg) {
        uint32_t bg = __builtin_bswap16(*p);
        bg = (bg | (bg << 16)) & 0x07E0F81F;
        bg += ((fg - bg) * alpha) >> 5;
        bg &= 0x07E0F81F;
        bg = (bg | (bg >> 16));
        *p = (Pixel)__builtin_bswap16((uint16_t)bg);
    }

    static inline __attribute__((always_inline)) void rgbBlend(Pixel *p, uint8_t alpha, uint32_t argb) {
        /* Preserve the original drawRgb expansion exactly. */
        uint32_t fg = ((argb >> 8) & 0xF800) | ((argb << 11) & 0x07E00000) | ((argb >> 3) & 0x1F);
        blend(p, alpha, fg);
    }

    static void fill(Pixel *p, uint32_t n, Pixel color) {
        if (n >= 16 && (uint8_t)color == (uint8_t)(color >> 8)) {
            memset(p, (uint8_t)color, n * 2);
            return;
        }
        if (((uintptr_t)p & 2) && n) {
            *p++ = color;
            n--;
        }
        uint32_t c32 = color | ((uint32_t)color << 16);
        uint32_t *p32 = (uint32_t *)p;
        for (uint32_t i = n >> 1; i > 0; i--) *p32++ = c32;
        if (n & 1) *(uint16_t *)p32 = color;
    }

    static inline __attribute__((always_inline)) Pixel imagePixel(const Image *img, uint32_t idx) {
        return ((const Pixel *)img->data)[idx];
    }

    static inline __attribute__((always_inline)) uint8_t imageAlpha(const Image *img, uint32_t idx) {
        const uint8_t *alpha = &((const uint8_t *)img->data)[(uint32_t)img->width * img->height * 2];
        uint8_t a = (idx & 1) ? (alpha[idx >> 1] >> 4) : (alpha[idx >> 1] & 0x0F);
        return (uint8_t)(((a * 0x11) + 4) >> 3);
    }
};

struct Argb8888Traits {
    using Pixel = uint32_t;
    static constexpr uint8_t ALPHA_OPAQUE = 0x20;

    static inline __attribute__((always_inline)) Pixel opaque(uint32_t stored) {
        return 0xFF000000u | (stored & 0x00FFFFFFu);
    }

    static inline __attribute__((always_inline)) Pixel fromArgb(uint32_t rgb) {
        return 0xFF000000u | (rgb & 0x00FFFFFFu);
    }

    static inline __attribute__((always_inline)) uint32_t blendColor(uint32_t stored) {
        return stored & 0x00FFFFFFu;
    }

    static inline __attribute__((always_inline)) uint32_t blendColorFromPixel(Pixel p) {
        return p & 0x00FFFFFFu;
    }

    static inline __attribute__((always_inline)) void blend(Pixel *p, uint8_t alpha, uint32_t fg) {
        uint32_t bg = *p;
        int32_t r = (int32_t)(bg & 0xFF) + (((int32_t)(fg & 0xFF) - (int32_t)(bg & 0xFF)) * alpha >> 5);
        int32_t g = (int32_t)((bg >> 8) & 0xFF) + (((int32_t)((fg >> 8) & 0xFF) - (int32_t)((bg >> 8) & 0xFF)) * alpha >> 5);
        int32_t b = (int32_t)((bg >> 16) & 0xFF) + (((int32_t)((fg >> 16) & 0xFF) - (int32_t)((bg >> 16) & 0xFF)) * alpha >> 5);
        *p = 0xFF000000u | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
    }

    static inline __attribute__((always_inline)) void rgbBlend(Pixel *p, uint8_t alpha, uint32_t argb) {
        blend(p, alpha, argb & 0x00FFFFFFu);
    }

    static void fill(Pixel *p, uint32_t n, Pixel color) {
        color = 0xFF000000u | (color & 0x00FFFFFFu);
        for (uint32_t i = 0; i < n; i++) p[i] = color;
    }

    static inline __attribute__((always_inline)) Pixel imagePixel(const Image *img, uint32_t idx) {
        return ((const Pixel *)img->data)[idx];
    }

    static inline __attribute__((always_inline)) uint8_t imageAlpha(const Image *img, uint32_t idx) {
        uint8_t a = (uint8_t)(((const Pixel *)img->data)[idx] >> 24);
        return (uint8_t)((a + 4) >> 3);
    }
};

template <class T> class Gfx {
public:
    using Pixel = typename T::Pixel;

    const int32_t width;
    const int32_t height;
    const int32_t clipX1;
    const int32_t clipY1;
    const int32_t clipX2;
    const int32_t clipY2;
    uint8_t * const data;

    Gfx(int32_t w, int32_t h, int32_t clipX1, int32_t clipY1, int32_t clipX2, int32_t clipY2, uint8_t *data);

    void blendPixel(uint8_t alpha, uint32_t color, int32_t x, int32_t y);
    void blendHLine(uint8_t alpha, uint32_t color, int32_t x1, int32_t x2, int32_t y);
    void blendVLine(uint8_t alpha, uint32_t color, int32_t y1, int32_t y2, int32_t x);
    void blendRect(uint8_t alpha, uint32_t color, int32_t x1, int32_t y1, int32_t x2, int32_t y2);

private:
    void drawCircle(uint32_t color, int32_t x, int32_t y, uint32_t d);
    void fillCircle(uint32_t color, int32_t x, int32_t y, uint32_t d);
public:
    void clear(uint32_t color);
    void clear(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h);
    void drawLine(uint32_t color, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
    void drawRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h);
    void fillRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h);
    void drawEllipse(uint32_t color, int32_t x, int32_t y, uint32_t w, uint32_t h);
    void fillEllipse(uint32_t color, int32_t x, int32_t y, uint32_t w, uint32_t h);
    void drawRoundRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r1, int32_t r2, int32_t r3, int32_t r4);
    void fillRoundRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r1, int32_t r2, int32_t r3, int32_t r4);
    void drawImage(Image *img, int32_t x, int32_t y);
    void drawImage(Image *img, int32_t x, int32_t y, uint16_t w, uint16_t h);
    void drawRgb(uint32_t *rgb, int32_t scanlength, int32_t x, int32_t y, int32_t w, int32_t h, bool processAlpha);
    void drawRegion(Image *img, int32_t sx, int32_t sy, int32_t sw, int32_t sh, uint8_t transform, int32_t x, int32_t y);
    void drawChar(uint32_t unicode, Font *font, uint32_t color, int32_t x, int32_t y);
    void drawLatin1(uint8_t *str, uint32_t len, Font *font, uint32_t color, int32_t x, int32_t y);
    void drawUTF16(uint8_t *str, uint32_t len, Font *font, uint32_t color, int32_t x, int32_t y);
private:
    Gfx(const Gfx &) = delete;
};

using Rgb565Gfx = Gfx<Rgb565Traits>;
using Argb8888Gfx = Gfx<Argb8888Traits>;

#endif /* __FLINT_SW_GFX_H */
