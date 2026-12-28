#include "cw_render.h"
#include <math.h>
#include <string.h>
#include "cw_exception.h"

static uint32_t cw_color_to_pixel(CW_Color color) {
    const uint32_t a = color.a;
    const uint32_t r = (color.r * a + 127u) / 255u;
    const uint32_t g = (color.g * a + 127u) / 255u;
    const uint32_t b = (color.b * a + 127u) / 255u;

    return (a << 24) | (r << 16) | (g << 8) | b;
}

void cw_render_clear(CW_Surface* surface) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    CW_DEBUG((size_t)surface->w <= SIZE_MAX / sizeof(uint32_t) / (size_t)surface->h);
    memset(surface->pixels, 0, sizeof(uint32_t) * (size_t)surface->w * (size_t)surface->h);
}

static void cw_render_set_pixel(CW_Surface* surface, int64_t x, int64_t y, uint32_t c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    if (x >= 0 && x < surface->w && y >= 0 && y < surface->h) {
        surface->pixels[(size_t)y * (size_t)surface->w + (size_t)x] = c;
    }
}

static uint32_t cw_render_blend_pixel(uint32_t dst, uint32_t src) {
    const uint32_t src_a = src >> 24;
    const uint32_t dst_a = dst >> 24;
    const uint32_t inverse_a = 255u - src_a;

    const uint32_t out_a = src_a + (dst_a * inverse_a + 127u) / 255u;
    const uint32_t out_r = ((src >> 16) & 0xFFu) + ((((dst >> 16) & 0xFFu) * inverse_a + 127u) / 255u);
    const uint32_t out_g = ((src >> 8) & 0xFFu) + ((((dst >> 8) & 0xFFu) * inverse_a + 127u) / 255u);
    const uint32_t out_b = (src & 0xFFu) + (((dst & 0xFFu) * inverse_a + 127u) / 255u);

    return (out_a << 24) | (out_r << 16) | (out_g << 8) | out_b;
}

static void cw_render_put_pixel(CW_Surface* surface, int64_t x, int64_t y, uint32_t c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    if (x >= 0 && x < surface->w && y >= 0 && y < surface->h) {
        const size_t offset = (size_t)y * (size_t)surface->w + (size_t)x;
        const uint32_t blended = cw_render_blend_pixel(surface->pixels[offset], c);
        cw_render_set_pixel(surface, x, y, blended);
    }
}

void cw_render_draw_point(CW_Surface* surface, int x, int y, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    cw_render_put_pixel(surface, x, y, cw_color_to_pixel(c));
}

static void cw_render_put_line(CW_Surface* surface, int64_t x1, int64_t y1, int64_t x2, int64_t y2, uint32_t c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    if (x2 < x1 || (x2 == x1 && y2 < y1)) {
        const int64_t swap_x = x1;
        const int64_t swap_y = y1;
        x1 = x2;
        y1 = y2;
        x2 = swap_x;
        y2 = swap_y;
    }

    int64_t dx = x2 - x1;
    int64_t dy = y2 - y1;
    const int64_t sx = dx < 0 ? (dx = -dx, -1) : 1;
    const int64_t sy = dy < 0 ? (dy = -dy, -1) : 1;
    int64_t x = x1, y = y1;

    if (dx > dy) {
        int64_t err = dx - 2 * dy;
        while (cw_render_put_pixel(surface, x, y, c), x != x2 || y != y2) {
            x += sx;
            if (err < 0) {
                y += sy;
                err += 2 * (dx - dy);
            } else {
                err -= 2 * dy;
            }
        }
    } else {
        int64_t err = dy - 2 * dx;
        while (cw_render_put_pixel(surface, x, y, c), x != x2 || y != y2) {
            y += sy;
            if (err < 0) {
                x += sx;
                err += 2 * (dy - dx);
            } else {
                err -= 2 * dx;
            }
        }
    }
}

void cw_render_draw_line(CW_Surface* surface, int x1, int y1, int x2, int y2, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    cw_render_put_line(surface, x1, y1, x2, y2, cw_color_to_pixel(c));
}

void cw_render_draw_bar(CW_Surface* surface, int x1, int y1, int x2, int y2, int t, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    if (t <= 1) {
        if (t == 1) cw_render_draw_line(surface, x1, y1, x2, y2, c);
        return;
    }

    if (x1 == x2 && y1 == y2) return;

    if (x2 < x1 || (x2 == x1 && y2 < y1)) {
        const int swap_x = x1;
        const int swap_y = y1;
        x1 = x2;
        y1 = y2;
        x2 = swap_x;
        y2 = swap_y;
    }

    const uint32_t p = cw_color_to_pixel(c);
    const double dx = (double)x2 - x1;
    const double dy = (double)y2 - y1;
    const double length = sqrt(dx * dx + dy * dy);
    const double unit_x = dx / length;
    const double unit_y = dy / length;

    const int64_t margin = ((int64_t)t + 1) / 2 + 1;
    int64_t min_x = (x1 < x2 ? x1 : x2) - margin;
    int64_t max_x = (x1 > x2 ? x1 : x2) + margin;
    int64_t min_y = (y1 < y2 ? y1 : y2) - margin;
    int64_t max_y = (y1 > y2 ? y1 : y2) + margin;

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= surface->w) max_x = (int64_t)surface->w - 1;
    if (max_y >= surface->h) max_y = (int64_t)surface->h - 1;
    if (min_x > max_x || min_y > max_y) return;

    const double half_t = t * 0.5;
    for (int64_t y = min_y; y <= max_y; ++y) {
        for (int64_t x = min_x; x <= max_x; ++x) {
            const double rx = (double)x - x1;
            const double ry = (double)y - y1;
            const double along = rx * unit_x + ry * unit_y;
            const double perp = -rx * unit_y + ry * unit_x;
            if (along >= 0.0 && along <= length && perp >= -half_t && perp < half_t) {
                cw_render_put_pixel(surface, x, y, p);
            }
        }
    }
}

void cw_render_draw_circle(CW_Surface* surface, int cx, int cy, int r, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    uint32_t p = cw_color_to_pixel(c);
    if (r <= 0) {
        if (r == 0) cw_render_put_pixel(surface, cx, cy, p);
        return;
    }

    int64_t x = r;
    int64_t y = 0;
    int64_t err = 1 - x;

    while (x >= y) {
        cw_render_put_pixel(surface, cx - x, cy + y, p);
        cw_render_put_pixel(surface, cx + x, cy + y, p);
        cw_render_put_pixel(surface, cx - x, cy - y, p);
        cw_render_put_pixel(surface, cx + x, cy - y, p);
        cw_render_put_pixel(surface, cx - y, cy + x, p);
        cw_render_put_pixel(surface, cx + y, cy + x, p);
        cw_render_put_pixel(surface, cx - y, cy - x, p);
        cw_render_put_pixel(surface, cx + y, cy - x, p);

        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}
void cw_render_draw_disk(CW_Surface* surface, int cx, int cy, int r, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    uint32_t p = cw_color_to_pixel(c);
    if (r <= 0) {
        if (r == 0) cw_render_put_pixel(surface, cx, cy, p);
        return;
    }

    int64_t x = r;
    int64_t y = 0;
    int64_t err = 1 - x;

    while (x >= y) {
        cw_render_put_line(surface, cx - x, cy + y, cx + x, cy + y, p);
        cw_render_put_line(surface, cx - x, cy - y, cx + x, cy - y, p);
        cw_render_put_line(surface, cx - y, cy + x, cx + y, cy + x, p);
        cw_render_put_line(surface, cx - y, cy - x, cx + y, cy - x, p);

        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

void cw_render_draw_ring(CW_Surface* surface, int cx, int cy, int r, int t, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    if (r < 0 || t <= 0) {
        return;
    }

    uint32_t p = cw_color_to_pixel(c);
    int64_t or = 2 * (int64_t)r + t - 1;
    int64_t ir = 2 * (int64_t)r - t + 1;
    if (ir < 0) ir = 0;
    int64_t ox2 = or;
    int64_t ix2 = ir;
    int64_t y = 0;
    int64_t oe2 = 2 - or;
    int64_t ie2 = 2 - ir;

    while (ox2 >= y * 2) {
        int64_t ox = ox2 / 2;
        int64_t ix = y * 2 > ix2 ? y : ix2 / 2;
        cw_render_put_line(surface, cx - ox, cy + y, cx - ix, cy + y, p);
        cw_render_put_line(surface, cx + ox, cy + y, cx + ix, cy + y, p);
        cw_render_put_line(surface, cx - ox, cy - y, cx - ix, cy - y, p);
        cw_render_put_line(surface, cx + ox, cy - y, cx + ix, cy - y, p);
        cw_render_put_line(surface, cx - y, cy + ox, cx - y, cy + ix, p);
        cw_render_put_line(surface, cx + y, cy + ox, cx + y, cy + ix, p);
        cw_render_put_line(surface, cx - y, cy - ox, cx - y, cy - ix, p);
        cw_render_put_line(surface, cx + y, cy - ox, cx + y, cy - ix, p);
        y++;
        if (oe2 < 0) {
            oe2 += 4 * y + 2;
        } else {
            ox2 -= 2;
            oe2 += 2 * (2 * y - ox2) + 2;
        }
        if (ix2 > 0) {
            if (ie2 < 0) {
                ie2 += 4 * y + 2;
            } else {
                ix2 -= 2;
                ie2 += 2 * (2 * y - ix2) + 2;
            }
        }
    }
}

void cw_render_draw_arm(
    CW_Surface* surface, int cx, int cy, int gap, int length, int thickness, int angle_deg, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    if (gap < 0 || length <= gap || thickness <= 0) return;

    const double angle = (angle_deg % 360) * 3.14159265358979323846 / 180.0;
    const double unit_x = cos(angle);
    const double unit_y = -sin(angle);
    const double near_x = (double)cx + gap * unit_x;
    const double near_y = (double)cy + gap * unit_y;
    const double far_x = (double)cx + length * unit_x;
    const double far_y = (double)cy + length * unit_y;
    const double half_t = thickness * 0.5;

    int64_t min_x = (int64_t)floor(fmin(near_x, far_x) - half_t) - 1;
    int64_t max_x = (int64_t)ceil(fmax(near_x, far_x) + half_t) + 1;
    int64_t min_y = (int64_t)floor(fmin(near_y, far_y) - half_t) - 1;
    int64_t max_y = (int64_t)ceil(fmax(near_y, far_y) + half_t) + 1;

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= surface->w) max_x = (int64_t)surface->w - 1;
    if (max_y >= surface->h) max_y = (int64_t)surface->h - 1;
    if (min_x > max_x || min_y > max_y) return;

    const uint32_t p = cw_color_to_pixel(c);
    for (int64_t y = min_y; y <= max_y; ++y) {
        for (int64_t x = min_x; x <= max_x; ++x) {
            const double rx = (double)x - cx;
            const double ry = (double)y - cy;
            const double along = rx * unit_x + ry * unit_y;
            const double perp = -rx * unit_y + ry * unit_x;
            if (along >= gap && along <= length && perp >= -half_t && perp < half_t) {
                cw_render_put_pixel(surface, x, y, p);
            }
        }
    }
}

void cw_render_draw_cross(CW_Surface* surface, const CW_Cross* cross) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL && cross != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    int cc_x = surface->w / 2 + cross->cross_x;
    int cc_y = surface->h / 2 + cross->cross_y;

    if (cross->image.pixels != NULL) {
        const int image_x = surface->w / 2 + cross->image_x - cross->image.w / 2;
        const int image_y = surface->h / 2 + cross->image_y - cross->image.h / 2;
        cw_render_draw_image(surface, &cross->image, image_x, image_y);
    }

    if (cross->inner_ring.enabled) {
        cw_render_draw_ring(
            surface, cc_x, cc_y, cross->inner_ring.radius, cross->inner_ring.thickness, cross->inner_ring.color);
    }

    if (cross->arms.enabled) {
        const bool enabled[4] = {
            cross->arms.right,
            cross->arms.up,
            cross->arms.left,
            cross->arms.down,
        };
        for (int i = 0; i < 4; ++i) {
            if (!enabled[i]) continue;
            cw_render_draw_arm(
                surface, cc_x, cc_y, cross->arms.gap, cross->arms.length, cross->arms.thickness,
                cross->angle_deg + i * 90.0, cross->arms.color);
        }
    }

    if (cross->outer_ring.enabled) {
        cw_render_draw_ring(
            surface, cc_x, cc_y, cross->outer_ring.radius, cross->outer_ring.thickness, cross->outer_ring.color);
    }
}

void cw_render_draw_image(CW_Surface* surface, const CW_Image* img, int x, int y) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    CW_DEBUG(img != NULL && img->pixels != NULL);
    CW_DEBUG(img->w > 0 && img->h > 0);

    for (int64_t i = 0; i < img->w; ++i) {
        if (x + i >= surface->w) break;
        for (int64_t j = 0; j < img->h; ++j) {
            if (y + j >= surface->h) break;
            cw_render_put_pixel(surface, x + i, y + j, img->pixels[(size_t)j * img->w + i]);
        }
    }
}
