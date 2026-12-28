#pragma once
#include <stdint.h>

/*
 * Colors are straight (not premultiplied) RGBA.
 * Surface pixels are premultiplied 0xAARRGGBB, matching a little-endian
 * 32 bpp Windows DIB (memory bytes B, G, R, A). The caller owns pixels.
 */
typedef struct CW_Color {
    uint8_t r, g, b, a;
} CW_Color;

typedef struct CW_Surface {
    uint32_t* pixels;
    int w, h;
} CW_Surface;

void cw_render_clear(CW_Surface* surface);

/*
 * Drawing operations composite each source pixel over the existing surface
 * with source-over semantics. Fully transparent sources are no-ops and fully
 * opaque sources replace the destination. Writes are clipped to the surface.
 */
void cw_render_draw_point(CW_Surface* surface, int x, int y, CW_Color c);
void cw_render_draw_line(CW_Surface* surface, int x1, int y1, int x2, int y2, CW_Color c);
void cw_render_draw_bar(CW_Surface* surface, int x1, int y1, int x2, int y2, int t, CW_Color c);

void cw_render_draw_circle(CW_Surface* surface, int cx, int cy, int r, CW_Color c);
void cw_render_draw_disk(CW_Surface* surface, int cx, int cy, int r, CW_Color c);

typedef struct CW_Ring {
    bool enabled;
    int radius;
    int thickness;
    CW_Color color;
} CW_Ring;

void cw_render_draw_ring(CW_Surface* surface, int cx, int cy, int r, int t, CW_Color c);

typedef struct CW_Arm {
    bool enabled;
    bool right;
    bool up;
    bool left;
    bool down;
    int gap;
    int length;
    int thickness;
    CW_Color color;
} CW_Arm;

void cw_render_draw_arm(
    CW_Surface* surface, int cx, int cy, int gap, int length, int thickness, int angle_deg, CW_Color c);

/*
 * Pixels are premultiplied 0xAARRGGBB. The owner of CW_Image owns pixels;
 * NULL means there is no image.
 */
typedef struct CW_Image {
    uint32_t* pixels;
    int w, h;
} CW_Image;

void cw_render_draw_image(CW_Surface* surface, const CW_Image* img, int x, int y);

/*
 * cross_x and cross_y offset the crosshair from the surface center.
 * image_x and image_y offset the image center from the surface center.
 */
typedef struct CW_Cross {
    CW_Ring inner_ring;
    CW_Arm arms;
    CW_Ring outer_ring;
    int cross_x;
    int cross_y;
    int angle_deg;
    CW_Image image;
    int image_x;
    int image_y;
} CW_Cross;

void cw_render_draw_cross(CW_Surface* surface, const CW_Cross* cross);
