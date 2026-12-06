#include <string.h>
#include "flint_sw_gfx.h"
#include "flint_fixed_point.h"

template <class T>
Gfx<T>::Gfx(int32_t w, int32_t h, int32_t clipX1, int32_t clipY1, int32_t clipX2, int32_t clipY2, uint8_t *data) :
width(w), height(h), clipX1(clipX1), clipY1(clipY1), clipX2(clipX2), clipY2(clipY2), data(data) {

}


template <class T>
void Gfx<T>::blendPixel(uint8_t alpha, uint32_t color, int32_t x, int32_t y) {
    if (clipX1 <= x && x <= clipX2 && clipY1 <= y && y <= clipY2) {
        Pixel *p = &((Pixel *)data)[y * width + x];
        T::blend(p, alpha, T::blendColor(color));
    }
}

template <class T>
void Gfx<T>::blendHLine(uint8_t alpha, uint32_t color, int32_t x1, int32_t x2, int32_t y) {
    if (clipY1 <= y && y <= clipY2) {
        x1 = GFX_MAX(clipX1, x1);
        x2 = GFX_MIN(clipX2, x2);
        if (x1 > x2) return;

        Pixel *p = &((Pixel *)data)[y * width + x1];
        Pixel *end = &((Pixel *)data)[y * width + x2];
        if (alpha == T::ALPHA_OPAQUE)
            T::fill(p, x2 - x1 + 1, T::opaque(color));
        else {
            uint32_t fg = T::blendColor(color);
            for (; p <= end; p++) T::blend(p, alpha, fg);
        }
    }
}

template <class T>
void Gfx<T>::blendVLine(uint8_t alpha, uint32_t color, int32_t y1, int32_t y2, int32_t x) {
    if (clipX1 <= x && x <= clipX2) {
        y1 = GFX_MAX(clipY1, y1);
        y2 = GFX_MIN(clipY2, y2);
        if (y1 > y2) return;

        Pixel *p = &((Pixel *)data)[y1 * width + x];
        Pixel *end = &((Pixel *)data)[y2 * width + x];
        if (alpha == T::ALPHA_OPAQUE)
            for (; p <= end; p += width) *p = T::opaque(color);
        else {
            uint32_t fg = T::blendColor(color);
            for (; p <= end; p += width) T::blend(p, alpha, fg);
        }
    }
}

template <class T>
void Gfx<T>::blendRect(uint8_t alpha, uint32_t color, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    x1 = GFX_MAX(clipX1, x1);
    x2 = GFX_MIN(clipX2, x2);
    if (x1 > x2) return;

    y1 = GFX_MAX(clipY1, y1);
    y2 = GFX_MIN(clipY2, y2);
    if (y1 > y2) return;

    if (alpha == T::ALPHA_OPAQUE) {
        Pixel opaque = T::opaque(color);
        if (x1 == x2) {
            Pixel *p = &((Pixel *)data)[y1 * width + x1];
            Pixel *end = &((Pixel *)data)[y2 * width + x1];
            for (; p <= end; p += width) *p = opaque;
        }
        else if (x1 == 0 && x2 == width - 1)
            T::fill(&((Pixel *)data)[y1 * width], (y2 - y1 + 1) * width, opaque);
        else {
            Pixel *p = &((Pixel *)data)[y1 * width + x1];
            uint32_t n = x2 - x1 + 1;
            for (int32_t y = y1; y <= y2; y++, p += width) T::fill(p, n, opaque);
        }
    }
    else {
        uint32_t fg = T::blendColor(color);
        if (x1 == x2) {
            Pixel *p = &((Pixel *)data)[y1 * width + x1];
            Pixel *end = &((Pixel *)data)[y2 * width + x1];
            for (; p <= end; p += width) T::blend(p, alpha, fg);
        }
        else for (int32_t y = y1; y <= y2; y++) {
            Pixel *p = &((Pixel *)data)[y * width + x1];
            Pixel *end = &((Pixel *)data)[y * width + x2];
            for (; p <= end; p++) T::blend(p, alpha, fg);
        }
    }
}

template <class T>
static inline bool isVisible(Gfx<T> *g, int32_t x, int32_t y, int32_t w, int32_t h) {
    if (x > g->clipX2 || (x + w) <= g->clipX1) return false;
    if (y > g->clipY2 || (y + h) <= g->clipY1) return false;
    return true;
}

template <class T>
void Gfx<T>::clear(uint32_t color) {
    T::fill((Pixel *)data, width * height, T::opaque(color));
}

template <class T>
void Gfx<T>::clear(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h) {
    blendRect(0x20, color, x, y, x + w - 1, y + h - 1);
}

template <class T>
void Gfx<T>::drawLine(uint32_t color, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    if (x1 == x2 && y1 == y2)
        return;
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    if (y1 == y2) {
        if (x1 > x2) GFX_SWAP(x1, x2);
        blendHLine(alpha, color, x1, x2, y1);
    }
    else if (x1 == x2) {
        if (y1 > y2) GFX_SWAP(y1, y2);
        blendVLine(alpha, color, y1, y2, x1);
    }
    else {
        int32_t err = 0;
        int32_t dx = GFX_ABS(x2 - x1);
        int32_t dy = GFX_ABS(y2 - y1);
        if (dx > dy) {
            if (x1 > x2) {
                GFX_SWAP(x1, x2);
                GFX_SWAP(y1, y2);
            }
            int8_t ystep = (y1 < y2) ? 1 : -1;
            int32_t y = y1;
            for (int32_t x = x1; x <= x2; x++) {
                uint8_t a = err * alpha / dx;
                blendPixel(alpha - a, color, x, y);
                blendPixel(a, color, x, y - ystep);
                err -= dy;
                if (err < 0) {
                    y += ystep;
                    err += dx;
                }
            }
        }
        else {
            if (y1 > y2) {
                GFX_SWAP(x1, x2);
                GFX_SWAP(y1, y2);
            }
            int8_t xstep = (x1 < x2) ? 1 : -1;
            int32_t x = x1;
            for (int32_t y = y1; y <= y2; y++) {
                uint8_t a = err * alpha / dy;
                blendPixel(alpha - a, color, x, y);
                blendPixel(a, color, x - xstep, y);
                err -= dx;
                if (err < 0) {
                    x += xstep;
                    err += dy;
                }
            }
        }
    }
}

template <class T>
void Gfx<T>::drawRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!isVisible(this, x, y, w, h)) return;
    uint8_t alpha = ((color >> 24) + 4) >> 3;

    int32_t xo1 = x;
    int32_t yo1 = y;
    int32_t xo2 = x + w;
    int32_t yo2 = y + h;

    int32_t xi1 = x;
    int32_t yi1 = y;
    int32_t xi2 = x + w;
    int32_t yi2 = y + h;

    blendRect(alpha, color, xo1, yo1, xo2, yi1);
    blendRect(alpha, color, xo1, yi2, xo2, yo2);

    yi1++;
    yi2--;

    blendRect(alpha, color, xo1, yi1, xi1, yi2);
    blendRect(alpha, color, xi2, yi1, xo2, yi2);
}

template <class T>
void Gfx<T>::fillRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h) {
    blendRect(((color >> 24) + 4) >> 3, color, x, y, x + w - 1, y + h - 1);
}

static void radiusAdjustment(int32_t w, int32_t h, int32_t &r1, int32_t &r2, int32_t &r3, int32_t &r4) {
    uint8_t scale = 128;
    if (r1 + r2 > w) scale = (w << 7) / (r1 + r2);
    if (r3 + r4 > w) scale = GFX_MIN(scale, (w << 7) / (r3 + r4));
    if (r1 + r4 > h) scale = GFX_MIN(scale, (h << 7) / (r1 + r4));
    if (r2 + r3 > h) scale = GFX_MIN(scale, (h << 7) / (r2 + r3));
    if (scale < 128) {
        r1 = r1 * scale >> 7;
        r2 = r2 * scale >> 7;
        r3 = r3 * scale >> 7;
        r4 = r4 * scale >> 7;
    }
}

template <class T>
static void plotH2(Gfx<T> *g, uint32_t color, FP cx, int32_t cy, FP x) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP px1 = cx - x;
    FP px2 = cx + x;

    uint8_t ai1 = px1.fraction(alpha);
    uint8_t ao1 = alpha - ai1;

    uint8_t ao2 = px2.fraction(alpha);
    uint8_t ai2 = alpha - ao2;

    g->blendPixel(ao1, color, px1, cy);
    if (ao2 > 0) g->blendPixel(ao2, color, px2, cy);
    ++px1;
    --px2;
    if (ai1 > 0) g->blendPixel(ai1, color, px1, cy);
    g->blendPixel(ai2, color, px2, cy);
}

template <class T>
static void plotH4(Gfx<T> *g, uint32_t color, FP cx, FP cy, FP x, FP y) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP px1 = cx - x;
    FP px2 = cx + x;
    int32_t py1 = cy - y;
    int32_t py2 = cy + y;

    uint8_t ai1 = px1.fraction(alpha);
    uint8_t ao1 = alpha - ai1;

    uint8_t ao2 = px2.fraction(alpha);
    uint8_t ai2 = alpha - ao2;

    g->blendPixel(ao1, color, px1, py1);
    g->blendPixel(ao1, color, px1, py2);
    if (ao2 > 0) {
        g->blendPixel(ao2, color, px2, py1);
        g->blendPixel(ao2, color, px2, py2);
    }
    ++px1;
    --px2;
    if (ai1 > 0) {
        g->blendPixel(ai1, color, px1, py1);
        g->blendPixel(ai1, color, px1, py2);
    }
    g->blendPixel(ai2, color, px2, py1);
    g->blendPixel(ai2, color, px2, py2);
}

template <class T>
static void plotV2(Gfx<T> *g, uint32_t color, int32_t cx, FP cy, FP y) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP py1 = cy - y;
    FP py2 = cy + y;

    uint8_t ai1 = py1.fraction(alpha);
    uint8_t ao1 = alpha - ai1;

    uint8_t ao2 = py2.fraction(alpha);
    uint8_t ai2 = alpha - ao2;

    g->blendPixel(ao1, color, cx, py1);
    if (ao2 > 0) g->blendPixel(ao2, color, cx, py2);
    ++py1;
    --py2;
    if (ai1 > 0) g->blendPixel(ai1, color, cx, py1);
    g->blendPixel(ai2, color, cx, py2);
}

template <class T>
static void plotV4(Gfx<T> *g, uint32_t color, FP cx, FP cy, FP x, FP y) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    int32_t px1 = cx - x;
    int32_t px2 = cx + x;
    FP py1 = cy - y;
    FP py2 = cy + y;

    uint8_t ai1 = py1.fraction(alpha);
    uint8_t ao1 = alpha - ai1;

    uint8_t ao2 = py2.fraction(alpha);
    uint8_t ai2 = alpha - ao2;

    g->blendPixel(ao1, color, px1, py1);
    g->blendPixel(ao1, color, px2, py1);
    if (ao2 > 0) {
        g->blendPixel(ao2, color, px1, py2);
        g->blendPixel(ao2, color, px2, py2);
    }
    ++py1;
    --py2;
    if (ai1 > 0) {
        g->blendPixel(ai1, color, px1, py1);
        g->blendPixel(ai1, color, px2, py1);
    }
    g->blendPixel(ai2, color, px1, py2);
    g->blendPixel(ai2, color, px2, py2);
}

template <class T>
void Gfx<T>::drawCircle(uint32_t color, int32_t x, int32_t y, uint32_t d) {
    if (!isVisible(this, x, y, d, d)) return;
    d++;
    FP cx = x + (FP)d / (int32_t)2;
    FP cy = y + (FP)d / (int32_t)2;
    FP rr = square((FP)d / (int32_t)2);
    FP yo, xo;
    FP ymax = FP::absMax(cy - clipY1, clipY2 - cy);
    if (cy - clipY2 > FP::ONE) yo = (d & 1) ? floor(cy - clipY2) : (floor(cy - clipY2) - FP::HALF);
    else if (clipY1 - cy > FP::ONE) yo = (d & 1) ? floor(clipY1 - cy) : (floor(clipY1 - cy) - FP::HALF);
    else yo = (d & 1) ? FP::ONE : FP::HALF;
    if (d & 1) {
        plotH2(this, color, cx, cy, (FP)d / (int32_t)2);
        plotV2(this, color, cx, cy, (FP)d / (int32_t)2);
    }
    while (true) {
        if (yo > ymax) return;
        xo = sqrt(rr - square(yo));
        if (xo >= yo) plotH4(this, color, cx, cy, xo, yo);
        else break;
        ++yo;
    }

    FP xmax = GFX_MIN(xo, GFX_MAX(cx - clipX1, clipX2 - cx));
    if (cx - clipX2 > FP::ONE) xo = (d & 1) ? floor(cx - clipX2) : (floor(cx - clipX2) - FP::HALF);
    else if (clipX1 - cx > FP::ONE) xo = (d & 1) ? floor(clipX1 - cx) : (floor(clipX1 - cx) - FP::HALF);
    else xo = (d & 1) ? FP::ONE : FP::HALF;
    for (; xo < xmax; ++xo) {
        yo = sqrt(rr - square(xo));
        plotV4(this, color, cx, cy, xo, yo);
    }
}

static inline int64_t ratioQ24(FP num, FP den) {
    return ((int64_t)num.raw() << 24) / den.raw();
}

static inline __attribute__((always_inline)) FP mulQ24(FP x, int64_t k) {
    return FP::fromRaw((int32_t)(((int64_t)x.raw() * k) >> 24));
}

template <class T>
void Gfx<T>::drawEllipse(uint32_t color, int32_t x, int32_t y, uint32_t w, uint32_t h) {
    if (w == h) return drawCircle(color, x, y, w);
    if (!isVisible(this, x, y, w, h)) return;
    w++;
    h++;
    FP cx = x + (FP)w / (int32_t)2;
    FP cy = y + (FP)h / (int32_t)2;
    FP aa = square((FP)w / (int32_t)2);
    FP bb = square((FP)h / (int32_t)2);
    int64_t kab = ratioQ24(aa, bb);
    int64_t kba = ratioQ24(bb, aa);

    FP yo, xo;
    FP ymax = FP::absMax(cy - clipY1, clipY2 - cy);
    if (cy - clipY2 > FP::ONE) yo = (h & 1) ? floor(cy - clipY2) : (floor(cy - clipY2) - FP::HALF);
    else if (clipY1 - cy > FP::ONE) yo = (h & 1) ? floor(clipY1 - cy) : (floor(clipY1 - cy) - FP::HALF);
    else yo = (h & 1) ? FP::ONE : FP::HALF;
    if (h & 1) plotH2(this, color, cx, cy, (FP)w / (int32_t)2);
    if (w & 1) plotV2(this, color, cx, cy, (FP)h / (int32_t)2);
    while (true) {
        if (yo > ymax) return;
        xo = sqrt(aa - mulQ24(square(yo), kab));
        if (xo >= mulQ24(yo, kab)) plotH4(this, color, cx, cy, xo, yo);
        else break;
        ++yo;
    }

    FP xmax = GFX_MIN(xo, GFX_MAX(cx - clipX1, clipX2 - cx));
    if (cx - clipX2 > FP::ONE) xo = (w & 1) ? floor(cx - clipX2) : (floor(cx - clipX2) - FP::HALF);
    else if (clipX1 - cx > FP::ONE) xo = (w & 1) ? floor(clipX1 - cx) : (floor(clipX1 - cx) - FP::HALF);
    else xo = (w & 1) ? FP::ONE : FP::HALF;
    for (; xo < xmax; ++xo) {
        yo = sqrt(bb - mulQ24(square(xo), kba));
        plotV4(this, color, cx, cy, xo, yo);
    }
}

template <class T>
static void drawHLineAA(Gfx<T> *g, uint32_t color, FP x1, FP x2, int32_t y) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    uint8_t a1 = alpha - x1.fraction(alpha);
    uint8_t a2 = x2.fraction(alpha);
    int32_t px1 = x1;
    int32_t px2 = x2;
    g->blendHLine(alpha, color, px1 + 1, px2 - 1, y);
    if (a1 > 0) g->blendPixel(a1, color, px1, y);
    if (a2 > 0) g->blendPixel(a2, color, px2, y);
}

template <class T>
static void drawHLineAA(Gfx<T> *g, uint32_t color, FP x1, int32_t x2, int32_t y) {
    int32_t px1 = x1;
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    uint8_t a1 = alpha - x1.fraction(alpha);
    g->blendHLine(alpha, color, px1 + 1, x2, y);
    if (a1 > 0) g->blendPixel(a1, color, px1, y);
}

template <class T>
static void drawHLineAA(Gfx<T> *g, uint32_t color, int32_t x1, FP x2, int32_t y) {
    int32_t px2 = x2;
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    uint8_t a2 = x2.fraction(alpha);
    g->blendHLine(alpha, color, x1, px2 - 1, y);
    if (a2 > 0) g->blendPixel(a2, color, px2, y);
}

template <class T>
static void drawVLineAA(Gfx<T> *g, uint32_t color, FP y1, int32_t y2, int32_t x) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    uint8_t a1 = alpha - y1.fraction(alpha);
    int32_t py = y1;
    g->blendVLine(alpha, color, py + 1, y2, x);
    if (a1 > 0) g->blendPixel(a1, color, x, py);
}

template <class T>
static void drawVLineAA(Gfx<T> *g, uint32_t color, int32_t y1, FP y2, int32_t x) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    uint8_t a2 = y2.fraction(alpha);
    int32_t py = y2;
    g->blendVLine(alpha, color, y1, py - 1, x);
    if (a2 > 0) g->blendPixel(a2, color, x, py);
}

template <class T>
static void fillEllipseHLine2(Gfx<T> *g, uint32_t color, FP cx, FP cy, FP x, FP y) {
    FP fx1 = cx - x;
    FP fx2 = cx + x;
    int32_t px1 = fx1;
    int32_t px2 = fx2;
    int32_t py1 = cy - y;
    int32_t py2 = cy + y;

    uint8_t alpha = ((color >> 24) + 4) >> 3;
    uint8_t a1 = alpha - fx1.fraction(alpha);
    uint8_t a2 = fx2.fraction(alpha);

    g->blendHLine(alpha, color, px1 + 1, px2 - 1, py1);
    if (a1 > 0) g->blendPixel(a1, color, px1, py1);
    if (a2 > 0) g->blendPixel(a2, color, px2, py1);

    g->blendHLine(alpha, color, px1 + 1, px2 - 1, py2);
    if (a1 > 0) g->blendPixel(a1, color, px1, py2);
    if (a2 > 0) g->blendPixel(a2, color, px2, py2);
}

template <class T>
static void fillEllipseVLine2(Gfx<T> *g, uint32_t color, int32_t cx, FP cy, FP yo, FP yi) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;

    FP fyo = cy - yo;
    int32_t pyo = fyo;
    int32_t pyi = cy - yi;
    uint8_t ao = alpha - fyo.fraction(alpha);
    g->blendVLine(alpha, color, pyo + 1, pyi, cx);
    if (ao > 0) g->blendPixel(ao, color, cx, pyo);

    fyo = cy + yo;
    pyo = fyo;
    pyi = cy + yi;
    ao = fyo.fraction(alpha);
    g->blendVLine(alpha, color, pyi, pyo - 1, cx);
    if (ao > 0) g->blendPixel(ao, color, cx, pyo);
}

template <class T>
static void fillEllipseVLine4(Gfx<T> *g, uint32_t color, FP cx, FP cy, FP yo, FP yi, FP x) {
    uint8_t alpha = ((color >> 24) + 4) >> 3;
    int32_t px1 = cx - x;
    int32_t px2 = cx + x;

    FP fyo = cy - yo;
    int32_t pyo = fyo;
    int32_t pyi = cy - yi;
    uint8_t ao = alpha - fyo.fraction(alpha);
    g->blendVLine(alpha, color, pyo + 1, pyi, px1);
    g->blendVLine(alpha, color, pyo + 1, pyi, px2);
    if (ao > 0) {
        g->blendPixel(ao, color, px1, pyo);
        g->blendPixel(ao, color, px2, pyo);
    }

    fyo = cy + yo;
    pyo = fyo;
    pyi = cy + yi;
    ao = fyo.fraction(alpha);
    g->blendVLine(alpha, color, pyi, pyo - 1, px1);
    g->blendVLine(alpha, color, pyi, pyo - 1, px2);
    if (ao > 0) {
        g->blendPixel(ao, color, px1, pyo);
        g->blendPixel(ao, color, px2, pyo);
    }
}

template <class T>
void Gfx<T>::fillCircle(uint32_t color, int32_t x, int32_t y, uint32_t d) {
    if (!isVisible(this, x, y, d, d)) return;
    FP r = (FP)d / (int32_t)2;
    FP cx = x + r;
    FP cy = y + r;
    FP rr = square(r);

    FP xo, yo;
    FP ymax = FP::absMax(cy - clipY1, clipY2 - cy);
    if ((cy - clipY2) >= FP::ONE) yo = (d & 1) ? floor(cy - clipY2) : (floor(cy - clipY2) - FP::HALF);
    else if (clipY1 - cy >= FP::ONE) yo = (d & 1) ? floor(clipY1 - cy) : (floor(clipY1 - cy) - FP::HALF);
    else yo = (d & 1) ? FP::ONE : FP::HALF;
    if (d & 1) drawHLineAA(this, color, cx - r, cx + r, cy);
    while (true) {
        if (yo > ymax) return;
        xo = sqrt(rr - square(yo));
        if (xo >= yo) fillEllipseHLine2(this, color, cx, cy, xo, yo);
        else break;
        ++yo;
    }

    FP yo0 = yo;
    FP xmax = GFX_MIN(xo, GFX_MAX(cx - clipX1, clipX2 - cx));
    if (cx - clipX2 > FP::ONE) xo = (d & 1) ? floor(cx - clipX2) : (floor(cx - clipX2) - FP::HALF);
    else if (clipX1 - cx > FP::ONE) xo = (d & 1) ? floor(clipX1 - cx) : (floor(clipX1 - cx) - FP::HALF);
    else xo = (d & 1) ? FP::ONE : FP::HALF;
    for (; xo < xmax; ++xo) {
        yo = sqrt(rr - square(xo));
        fillEllipseVLine4(this, color, cx, cy, yo, yo0, xo);
    }
    if (d & 1) fillEllipseVLine2(this, color, cx, cy, r, yo0);
}

template <class T>
void Gfx<T>::fillEllipse(uint32_t color, int32_t x, int32_t y, uint32_t w, uint32_t h) {
    if (w == h) return fillCircle(color, x, y, w);
    if (w == 0 || h == 0) return;
    if (!isVisible(this, x, y, w, h)) return;

    FP a = (FP)w / (int32_t)2;
    FP b = (FP)h / (int32_t)2;

    FP cx = x + a;
    FP cy = y + b;

    FP aa = square(a);
    FP bb = square(b);
    int64_t kab = ratioQ24(aa, bb);
    int64_t kba = ratioQ24(bb, aa);

    FP yo, xo;
    FP ymax = FP::absMax(cy - clipY1, clipY2 - cy);
    if (cy - clipY2 > FP::ONE) yo = (h & 1) ? floor(cy - clipY2) : (floor(cy - clipY2) - FP::HALF);
    else if (clipY1 - cy > FP::ONE) yo = (h & 1) ? floor(clipY1 - cy) : (floor(clipY1 - cy) - FP::HALF);
    else yo = (h & 1) ? FP::ONE : FP::HALF;
    if (h & 1) drawHLineAA(this, color, cx - a, cx + a, cy);
    while (true) {
        if (yo > ymax) return;
        xo = sqrt(aa - mulQ24(square(yo), kab));
        if (xo >= mulQ24(yo, kab)) fillEllipseHLine2(this, color, cx, cy, xo, yo);
        else break;
        ++yo;
    }

    FP yo0 = yo;
    FP xmax = GFX_MIN(xo, GFX_MAX(cx - clipX1, clipX2 - cx));
    if (cx - clipX2 > FP::ONE) xo = (w & 1) ? floor(cx - clipX2) : (floor(cx - clipX2) - FP::HALF);
    else if (clipX1 - cx > FP::ONE) xo = (w & 1) ? floor(clipX1 - cx) : (floor(clipX1 - cx) - FP::HALF);
    else xo = (w & 1) ? FP::ONE : FP::HALF;
    for (; xo < xmax; ++xo) {
        yo = sqrt(bb - mulQ24(square(xo), kba));
        fillEllipseVLine4(this, color, cx, cy, yo, yo0, xo);
    }
    if (w & 1) fillEllipseVLine2(this, color, cx, cy, b, yo0);
}

template <class T>
static void drawQuarterCircle1(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP cx = x + r + FP::HALF;
    FP cy = y + r + FP::HALF;
    FP rr = square(r + FP::HALF);

    FP xo, yo = (cy - g->clipY2 > FP::ONE) ? floor(cy - g->clipY2) : FP::ONE;
    while (true) {
        int32_t py = cy - yo;
        if (py < g->clipY1) return;
        FP yy = square(yo);
        xo = sqrt(rr - yy);
        if (xo > yo) {
            uint8_t ai = (cx - xo).fraction(alpha);
            uint8_t ao = alpha - ai;
            int32_t px = cx - xo;
            g->blendPixel(ao, color, px, py);
            if (ai > 0) g->blendPixel(ai, color, px + 1, py);
        }
        else break;
        ++yo;
    }

    FP xmax = GFX_MIN(floor(xo), cx - g->clipX1);
    xo = (cx - g->clipX2 > FP::ONE) ? floor(cx - g->clipX2) : FP::ONE;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(rr - square(xo));
        uint8_t ai = (cy - yo).fraction(alpha);
        uint8_t ao = alpha - ai;
        int32_t px = cx - xo;
        int32_t py = cy - yo;
        g->blendPixel(ao, color, px, py);
        if (ai > 0) g->blendPixel(ai, color, px, py + 1);
    }
}

template <class T>
static void drawQuarterCircle2(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP cx = x - FP::HALF;
    FP cy = y + r + FP::HALF;
    FP rr = square(r + FP::HALF);

    FP xo, yo = (cy - g->clipY2 > FP::ONE) ? floor(cy - g->clipY2) : FP::ONE;
    while (true) {
        int32_t py = cy - yo;
        if (py < g->clipY1) return;
        FP yy = square(yo);
        xo = sqrt(rr - yy);
        if (xo > yo) {
            uint8_t ao = (cx + xo).fraction(alpha);
            uint8_t ai = alpha - ao;
            int32_t px = cx + xo;
            g->blendPixel(ao, color, px, py);
            if (ai > 0) g->blendPixel(ai, color, px - 1, py);
        }
        else break;
        ++yo;
    }

    FP xmax = GFX_MIN(floor(xo), g->clipX2 - cx);
    xo = (g->clipX1 - cx  > FP::ONE) ? floor(g->clipX1 - cx) : FP::ONE;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(rr - square(xo));
        uint8_t ai = (cy - yo).fraction(alpha);
        uint8_t ao = alpha - ai;
        int32_t px = cx + xo;
        int32_t py = cy - yo;
        g->blendPixel(ao, color, px, py);
        if (ai > 0) g->blendPixel(ai, color, px, py + 1);
    }
}

template <class T>
static void drawQuarterCircle3(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP cx = x - FP::HALF;
    FP cy = y - FP::HALF;
    FP rr = square(r + FP::HALF);

    FP xo, yo = (g->clipY1 - cy > FP::ONE) ? floor(g->clipY1 - cy) : FP::ONE;
    while (true) {
        int32_t py = cy + yo;
        if (py > g->clipY2) return;
        FP yy = square(yo);
        xo = sqrt(rr - yy);
        if (xo > yo) {
            uint8_t ao = (cx + xo).fraction(alpha);
            uint8_t ai = alpha - ao;
            int32_t px = cx + xo;
            g->blendPixel(ao, color, px, py);
            if (ai > 0) g->blendPixel(ai, color, px - 1, py);
        }
        else break;
        ++yo;
    }

    FP xmax = GFX_MIN(floor(xo), g->clipX2 - cx);
    xo = (g->clipX1 - cx > FP::ONE) ? floor(g->clipX1 - cx) : FP::ONE;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(rr - square(xo));
        uint8_t ao = (cy + yo).fraction(alpha);
        uint8_t ai = alpha - ao;
        int32_t px = cx + xo;
        int32_t py = cy + yo;
        g->blendPixel(ao, color, px, py);
        if (ai > 0) g->blendPixel(ai, color, px, py - 1);
    }
}

template <class T>
static void drawQuarterCircle4(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    uint8_t alpha = ((color >> 24) + 4) >> 3;
    FP cx = x + r + FP::HALF;
    FP cy = y - FP::HALF;
    FP rr = square(r + FP::HALF);

    FP xo, yo = (g->clipY1 - cy > FP::ONE) ? floor(g->clipY1 - cy) : FP::ONE;
    while (true) {
        int32_t py = cy + yo;
        if (py > g->clipY2) return;
        FP yy = square(yo);
        xo = sqrt(rr - yy);
        if (xo > yo) {
            uint8_t ai = (cx - xo).fraction(alpha);
            uint8_t ao = alpha - ai;
            int32_t px = cx - xo;
            g->blendPixel(ao, color, px, py);
            if (ai > 0) g->blendPixel(ai, color, px + 1, py);
        }
        else break;
        ++yo;
    }

    FP xmax = GFX_MIN(floor(xo), cx - g->clipX1);
    xo = (cx - g->clipX2 > FP::ONE) ? floor(cx - g->clipX2) : FP::ONE;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(rr - square(xo));
        uint8_t ao = (cy + yo).fraction(alpha);
        uint8_t ai = alpha - ao;
        int32_t px = cx - xo;
        int32_t py = cy + yo;
        g->blendPixel(ao, color, px, py);
        if (ai > 0) g->blendPixel(ai, color, px, py - 1);
    }
}

template <class T>
void Gfx<T>::drawRoundRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r1, int32_t r2, int32_t r3, int32_t r4) {
    if (!isVisible(this, x, y, w, h)) return;
    radiusAdjustment(w, h, r1, r2, r3, r4);

    uint8_t a1 = ((color >> 24) + 4) >> 3;
    blendHLine(a1, color, x + r1, x + w - r2, y);
    blendHLine(a1, color, x + r4, x + w - r3, y + h);
    blendVLine(a1, color, y + r1, y + h - r4, x);
    blendVLine(a1, color, y + r2, y + h - r3, x + w);
    if (r1 > 0) drawQuarterCircle1(this, color, x, y, r1);
    if (r2 > 0) drawQuarterCircle2(this, color, x + w - r2 + 1, y, r2);
    if (r3 > 0) drawQuarterCircle3(this, color, x + w - r3 + 1, y + h - r3 + 1, r3);
    if (r4 > 0) drawQuarterCircle4(this, color, x, y + h - r4 + 1, r4);
}

template <class T>
static void fillQuarterCircle1(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    int32_t cx = x + r;
    int32_t cy = y + r;
    FP aa = r * r;

    FP xo;
    FP yo = (cy - g->clipY2 > 1) ? (cy - g->clipY2 - FP::HALF) : FP::HALF;
    while (true) {
        int32_t py = cy - yo;
        if (py < g->clipY1) return;
        xo = sqrt(aa - square(yo));
        if (xo >= yo) drawHLineAA(g, color, cx - xo, cx - 1, py);
        else break;
        ++yo;
    }

    int32_t yo0 = cy - yo;
    FP xmax = GFX_MIN(xo, (FP)(cx - g->clipX1));
    xo = (cx - g->clipX2 > 1) ? (cx - g->clipX2 - FP::HALF) : FP::HALF;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(aa - square(xo));
        drawVLineAA(g, color, cy - yo, yo0, cx - xo);
    }
}

template <class T>
static void fillQuarterCircle2(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    int32_t cy = y + r;
    FP aa = r * r;

    FP xo;
    FP yo = (cy - g->clipY2 > 1) ? (cy - g->clipY2 - FP::HALF) : FP::HALF;
    while (true) {
        int32_t py = cy - yo;
        if (py < g->clipY1) return;
        xo = sqrt(aa - square(yo));
        if (xo >= yo) drawHLineAA(g, color, x, x + xo, py);
        else break;
        ++yo;
    }

    int32_t yo0 = cy - yo;
    FP xmax = GFX_MIN(xo, (FP)(g->clipX2 - x));
    xo = (g->clipX1 - x > 1) ? (g->clipX1 - x - FP::HALF) : FP::HALF;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(aa - square(xo));
        drawVLineAA(g, color, cy - yo, yo0, x + xo);
    }
}

template <class T>
static void fillQuarterCircle3(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    FP aa = r * r;
    FP xo;
    FP yo = (g->clipY1 - y > 1) ? (g->clipY1 - y - FP::HALF) : FP::HALF;
    while (true) {
        int32_t py = y + yo;
        if (py >  g->clipY2) return;
        xo = sqrt(aa - square(yo));
        if (xo >= yo) drawHLineAA(g, color, x, x + xo, py);
        else break;
        ++yo;
    }

    int32_t yo0 = y + yo;
    FP xmax = GFX_MIN(xo, (FP)(g->clipX2 - x));
    xo = (g->clipX1 - x > 1) ? (g->clipX1 - x - FP::HALF) : FP::HALF;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(aa - square(xo));
        drawVLineAA(g, color, yo0, y + yo, x + xo);
    }
}

template <class T>
static void fillQuarterCircle4(Gfx<T> *g, uint32_t color, int32_t x, int32_t y, int32_t r) {
    if (!isVisible(g, x, y, r, r)) return;

    int32_t cx = x + r;
    FP aa = r * r;

    FP xo;
    FP yo = (g->clipY1 - y > 1) ? (g->clipY1 - y - FP::HALF) : FP::HALF;
    while (true) {
        int32_t py = y + yo;
        if (py >  g->clipY2) return;
        xo = sqrt(aa - square(yo));
        if (xo >= yo) drawHLineAA(g, color, cx - xo, cx - 1, py);
        else break;
        ++yo;
    }

    int32_t yo0 = y + yo;
    FP xmax = GFX_MIN(xo, (FP)(cx - g->clipX1));
    xo = (cx - g->clipX2 > 1) ? (cx - g->clipX2 - FP::HALF) : FP::HALF;
    for (; xo <= xmax; ++xo) {
        yo = sqrt(aa - square(xo));
        drawVLineAA(g, color, yo0, y + yo, cx - xo);
    }
}

template <class T>
void Gfx<T>::fillRoundRect(uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r1, int32_t r2, int32_t r3, int32_t r4) {
    if (!isVisible(this, x, y, w, h)) return;
    radiusAdjustment(w, h, r1, r2, r3, r4);

    uint8_t alpha = ((color >> 24) + 4) >> 3;
    int32_t x1, x2;
    int32_t y1 = GFX_MAX(clipY1 - y, 0);
    int32_t y2 = GFX_MIN(clipY2 - y, h - 1);

    for (int32_t i = y1; i <= y2; i++) {
        x1 = x + (i < r1 ? r1 : (i >= (h - r4) ? r4 : 0));
        x2 = x + w - 1 - (i < r2 ? r2 : (i >= (h - r3) ? r3 : 0));
        blendHLine(alpha, color, x1, x2, i + y);
    }

    if (r1 > 0) fillQuarterCircle1(this, color, x, y, r1);
    if (r2 > 0) fillQuarterCircle2(this, color, x + w - r2, y, r2);
    if (r3 > 0) fillQuarterCircle3(this, color, x + w - r3, y + h - r3, r3);
    if (r4 > 0) fillQuarterCircle4(this, color, x, y + h - r4, r4);
}

template <class T>
static void drawImageOpaque(Gfx<T> *g, Image *img, int32_t x, int32_t y) {
    using Pixel = typename T::Pixel;
    int32_t cx1 = GFX_MAX(GFX_MAX(x, (int32_t)g->clipX1), 0);
    int32_t cy1 = GFX_MAX(GFX_MAX(y, (int32_t)g->clipY1), 0);
    int32_t cx2 = GFX_MIN(GFX_MIN(x + (int32_t)img->width,  (int32_t)g->clipX2 + 1), (int32_t)g->width);
    int32_t cy2 = GFX_MIN(GFX_MIN(y + (int32_t)img->height, (int32_t)g->clipY2 + 1), (int32_t)g->height);
    if (cx1 >= cx2 || cy1 >= cy2) return;
    int32_t w = cx2 - cx1;
    for (int32_t dy = cy1; dy < cy2; dy++) {
        Pixel *src = &((Pixel *)img->data)[(dy - y) * (int32_t)img->width + (cx1 - x)];
        Pixel *des = &((Pixel *)g->data)[dy * (int32_t)g->width + cx1];
        memcpy(des, src, (size_t)w * sizeof(Pixel));
    }
}

template <class T>
static void drawImageAlpha(Gfx<T> *g, Image *img, int32_t x, int32_t y) {
    using Pixel = typename T::Pixel;
    int32_t cx1 = GFX_MAX(GFX_MAX(x, (int32_t)g->clipX1), 0);
    int32_t cy1 = GFX_MAX(GFX_MAX(y, (int32_t)g->clipY1), 0);
    int32_t cx2 = GFX_MIN(GFX_MIN(x + (int32_t)img->width,  (int32_t)g->clipX2 + 1), (int32_t)g->width);
    int32_t cy2 = GFX_MIN(GFX_MIN(y + (int32_t)img->height, (int32_t)g->clipY2 + 1), (int32_t)g->height);
    if (cx1 >= cx2 || cy1 >= cy2) return;
    for (int32_t dy = cy1; dy < cy2; dy++) {
        int32_t sy = dy - y;
        Pixel *src = &((Pixel *)img->data)[sy * (int32_t)img->width];
        Pixel *des = &((Pixel *)g->data)[dy * (int32_t)g->width];
        for (int32_t dx = cx1; dx < cx2; dx++) {
            int32_t sx = dx - x;
            uint32_t aIdx = (uint32_t)sy * img->width + sx;
            uint8_t a = T::imageAlpha(img, aIdx);
            if (a == T::ALPHA_OPAQUE) {
                des[dx] = T::opaque(src[sx]);
                continue;
            }
            if (a == 0) continue;
            T::blend(&des[dx], a, T::blendColorFromPixel(src[sx]));
        }
    }
}

template <class T>
static void drawImageOpaque(Gfx<T> *g, Image *img, int32_t x, int32_t y, uint16_t w, uint16_t h) {
    using Pixel = typename T::Pixel;
    if (w == img->width && h == img->height) return drawImageOpaque(g, img, x, y);
    if (w == 0 || h == 0) return;
    int32_t imgx = GFX_MAX(g->clipX1, x) - x;
    int32_t imgy = GFX_MAX(g->clipY1, y) - y;
    int32_t imgw = GFX_MIN(g->clipX2 + 1, x + w) - x;
    int32_t imgh = GFX_MIN(g->clipY2 + 1, y + h) - y;
    if (imgx >= imgw) return;
    for (; imgy < imgh; imgy++) {
        Pixel *src = &((Pixel *)img->data)[(imgy * img->height / h) * img->width];
        Pixel *des = &((Pixel *)g->data)[(imgy + y) * g->width + x];
        for (int32_t i = imgx; i < imgw; i++) des[i] = src[i * img->width / w];
    }
}

template <class T>
static void drawImageAlpha(Gfx<T> *g, Image *img, int32_t x, int32_t y, uint16_t w, uint16_t h) {
    using Pixel = typename T::Pixel;
    if (w == img->width && h == img->height) return drawImageAlpha(g, img, x, y);
    if (w == 0 || h == 0) return;
    int32_t imgx = GFX_MAX(g->clipX1, x) - x;
    int32_t imgy = GFX_MAX(g->clipY1, y) - y;
    int32_t imgw = GFX_MIN(g->clipX2 + 1, x + w) - x;
    int32_t imgh = GFX_MIN(g->clipY2 + 1, y + h) - y;
    if (imgx >= imgw) return;
    for (; imgy < imgh; imgy++) {
        uint32_t tmp = (imgy * img->height / h) * img->width;
        Pixel *src = &((Pixel *)img->data)[tmp];
        Pixel *des = &((Pixel *)g->data)[(imgy + y) * g->width + x];
        for (int32_t i = imgx; i < imgw; i++) {
            uint32_t srcIdx = i * img->width / w;
            uint32_t aIdx = tmp + srcIdx;
            uint8_t a = T::imageAlpha(img, aIdx);
            if (a == T::ALPHA_OPAQUE) {
                des[i] = T::opaque(src[srcIdx]);
                continue;
            }
            if (a == 0) continue;
            T::blend(&des[i], a, T::blendColorFromPixel(src[srcIdx]));
        }
    }
}

template <class T>
void Gfx<T>::drawImage(Image *img, int32_t x, int32_t y) {
    if (img->hasAlpha)
        return drawImageAlpha(this, img, x, y);
    else
        return drawImageOpaque(this, img, x, y);
}

template <class T>
void Gfx<T>::drawImage(Image *img, int32_t x, int32_t y, uint16_t w, uint16_t h) {
    if (img->hasAlpha)
        return drawImageAlpha(this, img, x, y, w, h);
    else
        return drawImageOpaque(this, img, x, y, w, h);
}

template <class T>
void Gfx<T>::drawRgb(uint32_t *rgb, int32_t scanlength, int32_t x, int32_t y, int32_t w, int32_t h, bool processAlpha) {
    if (w <= 0 || h <= 0) return;
    int32_t cx1 = GFX_MAX(GFX_MAX(x, clipX1), 0);
    int32_t cy1 = GFX_MAX(GFX_MAX(y, clipY1), 0);
    int32_t cx2 = (int32_t)GFX_MIN(GFX_MIN((int64_t)x + w, (int64_t)clipX2 + 1), (int64_t)width);
    int32_t cy2 = (int32_t)GFX_MIN(GFX_MIN((int64_t)y + h, (int64_t)clipY2 + 1), (int64_t)height);
    if (cx1 >= cx2 || cy1 >= cy2) return;

    Pixel *fb = (Pixel *)data;
    for (int32_t py = cy1; py < cy2; py++) {
        const uint32_t *s = &rgb[(py - y) * scanlength + (cx1 - x)];
        Pixel *d = &fb[py * width + cx1];
        Pixel *end = &fb[py * width + cx2];
        if (!processAlpha) {
            for (; d < end; d++, s++) *d = T::fromArgb(*s);
        }
        else for (; d < end; d++, s++) {
            uint32_t c = *s;
            uint32_t a = c >> 24;
            if (a == 0) continue;
            if (a == 0xFF) {
                *d = T::fromArgb(c);
                continue;
            }
            a = (a + 4) >> 3;
            T::rgbBlend(d, (uint8_t)a, c);
        }
    }
}

template <class T>
void Gfx<T>::drawRegion(Image *img, int32_t sx, int32_t sy, int32_t sw, int32_t sh, uint8_t transform, int32_t x, int32_t y) {
    if (sw <= 0 || sh <= 0 || transform > 7) return;

    const int32_t iw = img->width;
    const int32_t top = sy * iw, bottom = (sy + sh - 1) * iw;
    const int32_t left = sx, right = sx + sw - 1;
    int32_t base, du, dv;
    switch (transform) {
        case 0:  base = top + left;     du = 1;   dv = iw;  break; // NONE
        case 1:  base = bottom + left;  du = 1;   dv = -iw; break; // MIRROR_ROT180
        case 2:  base = top + right;    du = -1;  dv = iw;  break; // MIRROR
        case 3:  base = bottom + right; du = -1;  dv = -iw; break; // ROT180
        case 4:  base = top + left;     du = iw;  dv = 1;   break; // MIRROR_ROT270
        case 5:  base = bottom + left;  du = -iw; dv = 1;   break; // ROT90
        case 6:  base = top + right;    du = iw;  dv = -1;  break; // ROT270
        default: base = bottom + right; du = -iw; dv = -1;  break; // MIRROR_ROT90
    }
    const int32_t dw = (transform & 4) ? sh : sw;
    const int32_t dh = (transform & 4) ? sw : sh;

    int32_t cx1 = GFX_MAX(GFX_MAX(x, clipX1), 0);
    int32_t cy1 = GFX_MAX(GFX_MAX(y, clipY1), 0);
    int32_t cx2 = (int32_t)GFX_MIN(GFX_MIN((int64_t)x + dw, (int64_t)clipX2 + 1), (int64_t)width);
    int32_t cy2 = (int32_t)GFX_MIN(GFX_MIN((int64_t)y + dh, (int64_t)clipY2 + 1), (int64_t)height);
    if (cx1 >= cx2 || cy1 >= cy2) return;

    const Pixel *src = (const Pixel *)img->data;
    Pixel *fb = (Pixel *)data;
    for (int32_t py = cy1; py < cy2; py++) {
        int32_t idx = base + (cx1 - x) * du + (py - y) * dv;
        Pixel *d = &fb[py * width + cx1];
        Pixel *end = &fb[py * width + cx2];
        if (!img->hasAlpha) {
            if (du == 1)
                memcpy(d, &src[idx], (size_t)(end - d) * sizeof(Pixel));
            else for (; d < end; d++, idx += du)
                *d = T::opaque(src[idx]);
        }
        else for (; d < end; d++, idx += du) {
            uint8_t a = T::imageAlpha(img, idx);
            if (a == T::ALPHA_OPAQUE) {
                *d = T::opaque(src[idx]);
                continue;
            }
            if (a == 0) continue;
            T::blend(d, a, T::blendColorFromPixel(src[idx]));
        }
    }
}

template <class T>
static void drawChar(Gfx<T> *g, const CharInfo *c, uint32_t color, int32_t x, int32_t y) {
    using Pixel = typename T::Pixel;
    int32_t cx0 = GFX_MAX(g->clipX1 - x, 0);
    int32_t cxw = GFX_MIN(g->clipX2 - x + 1, (int32_t)c->getWidth());
    if (cx0 >= cxw) return;

    int32_t y0 = y + c->getYOffset();
    int32_t cy0 = GFX_MAX(g->clipY1 - y0, 0);
    int32_t cyh = GFX_MIN(g->clipY2 - y0 + 1, (int32_t)c->getHeight());
    if (cy0 >= cyh) return;

    uint32_t alpha = ((color >> 24) + 4) >> 3;
    if (alpha == 0) return;

    Pixel *row = &((Pixel *)g->data)[(y0 + cy0) * g->width + x];
    if (alpha == T::ALPHA_OPAQUE) {
        Pixel c16 = T::opaque(color);
        for (int32_t cy = cy0; cy < cyh; cy++, row += g->width) {
            for (int32_t cx = cx0; cx < cxw; cx++)
                if (c->getPixel(cx, cy)) row[cx] = c16;
        }
    }
    else {
        uint32_t fg = T::blendColor(color);
        for (int32_t cy = cy0; cy < cyh; cy++, row += g->width) {
            for (int32_t cx = cx0; cx < cxw; cx++)
                if (c->getPixel(cx, cy)) T::blend(&row[cx], alpha, fg);
        }
    }
}

template <class T>
void Gfx<T>::drawChar(uint32_t unicode, Font *font, uint32_t color, int32_t x, int32_t y) {
    if (x > clipX2 || y > clipY2) return;

    const CharInfo *c = font->getChar(unicode);
    if (c != NULL)
        ::drawChar((Gfx<T> *)this, c, color, x, y);
    else
        fillRect(color, x, y, font->getStdWidth(), font->getStdHeight());
}

template <class T>
void Gfx<T>::drawLatin1(uint8_t *str, uint32_t len, Font *font, uint32_t color, int32_t x, int32_t y) {
    uint8_t space = font->getSpaceWidth();
    space = GFX_MAX(space / 4, 1);

    while (len--) {
        if (x > clipX2) return;
        const CharInfo *c = font->getChar(*str++);
        if (c != NULL) {
            ::drawChar((Gfx<T> *)this, c, color, x, y);
            x += c->getWidth() + space;
        }
        else {
            uint8_t stdWidth = font->getStdWidth();
            fillRect(color, x, y, stdWidth, font->getStdHeight());
            x += stdWidth + space;
        }
    }
}

template <class T>
void Gfx<T>::drawUTF16(uint8_t *str, uint32_t len, Font *font, uint32_t color, int32_t x, int32_t y) {
    uint8_t space = font->getSpaceWidth();
    space = GFX_MAX(space / 4, 1);

    while (len--) {
        if (x > clipX2) return;
        uint16_t unicode = str[0] | (str[1] << 8);
        const CharInfo *c = font->getChar(unicode);
        if (c != NULL) {
            ::drawChar((Gfx<T> *)this, c, color, x, y);
            x += c->getWidth() + space;
        }
        else {
            uint8_t stdWidth = font->getStdWidth();
            fillRect(color, x, y, stdWidth, font->getStdHeight());
            x += stdWidth + space;
        }
        str += 2;
    }
}

template class Gfx<Rgb565Traits>;
template class Gfx<Argb8888Traits>;
