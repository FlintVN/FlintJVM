
#ifndef __FLINT_GFX_HOOKS_H
#define __FLINT_GFX_HOOKS_H

#include <stdint.h>

/*
 * Optional platform 2D-acceleration hooks for the ARGB8888 drawing path.
 * flintjvm falls back to its software rasterizer whenever a hook is absent or
 * returns false.  A platform can map a Graphics surface to GPU-visible memory
 * (mapSurface) and accelerate individual primitives (clear/fillRect); all
 * other primitives keep using the software rasterizer, but on the mapped
 * surface, so a single shadow surface stays authoritative.
 *
 * sync() is called by the display present path with the Java surface pointer
 * so the platform can copy the GPU shadow back into the Java byte[].
 */
enum FlintGfxOp {
    FLINT_GFX_OP_DRAW_LINE = 1,
    FLINT_GFX_OP_DRAW_RECT,
    FLINT_GFX_OP_DRAW_ROUND_RECT,
    FLINT_GFX_OP_FILL_ROUND_RECT,
    FLINT_GFX_OP_DRAW_ELLIPSE,
    FLINT_GFX_OP_FILL_ELLIPSE,
    FLINT_GFX_OP_DRAW_ARC,
    FLINT_GFX_OP_FILL_ARC,
    FLINT_GFX_OP_DRAW_POLYGON,
    FLINT_GFX_OP_FILL_POLYGON
};

struct FlintGfxSurfaceInfo {
    void *virt;        /* CPU-visible shadow pixels */
    uint64_t phys;     /* physical address for VO scanout */
    int32_t width;
    int32_t height;
    int32_t stride;    /* bytes per row */
    int32_t bpp;
    uint32_t poolId;   /* VO/VB pool that owns the buffer, if any */
};

struct FlintGfxHooks {
    /* Returns a writable ARGB8888 pixel buffer for this Graphics object, or
     * the original javaData when acceleration is unavailable. */
    void *(*mapSurface)(void *flint, void *graphics, void *javaData,
                        int32_t width, int32_t height);

    /* Returns true when the clear was fully handled by hardware. */
    bool (*clear)(void *flint, void *graphics, uint32_t color, bool hasColor,
                  int32_t x, int32_t y, int32_t w, int32_t h, bool hasRect);

    /* Returns true when the fill was fully handled by hardware. */
    bool (*fillRect)(void *flint, void *graphics, uint32_t color,
                     int32_t x, int32_t y, int32_t w, int32_t h);

    /* Geometry primitives.  For DRAW_LINE (x,y) is the start point and
     * (w,h) is the end point; for the other ops they are the bounding box.
     * points/pointCount are used by the polygon ops. */
    bool (*geometry)(void *flint, void *graphics, int32_t op, uint32_t color,
                     int32_t x, int32_t y, int32_t w, int32_t h,
                     int32_t r1, int32_t r2, int32_t r3, int32_t r4,
                     float startAngle, float sweepAngle,
                     const void *points, int32_t pointCount);

    /* Copy the dirty rectangle of the GPU shadow back into Java memory. */
    void (*sync)(const void *javaData, int32_t x, int32_t y, int32_t w, int32_t h);

    /* Describe the GPU shadow backing a Java surface, for direct scanout. */
    bool (*getSurfaceInfo)(const void *javaData, FlintGfxSurfaceInfo *info);
};

extern "C" FlintGfxHooks *FlintGfxGetHooks(void) __attribute__((weak));
extern "C" void FlintGfxReleaseProcess(void *flint) __attribute__((weak));
/* Called by the board HAL after a successful physical scanout insert. */
extern "C" void FlintGfxMarkPresented(uint64_t phys, const void *vfInfo) __attribute__((weak));
/* Implemented by the board HAL: block until the VO releases this frame. */
extern "C" void FlintGfxWaitReleased(const void *vfInfo) __attribute__((weak));

#endif /* __FLINT_GFX_HOOKS_H */
