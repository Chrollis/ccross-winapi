#include "cw_render.h"
#include <math.h>
#include <string.h>
#include "cw_exception.h"

#define CW_RENDER_SAMPLE_DIM 8
#define CW_RENDER_SAMPLE_COUNT (CW_RENDER_SAMPLE_DIM * CW_RENDER_SAMPLE_DIM)

static const double cw_render_sample_offsets[CW_RENDER_SAMPLE_DIM] = {
    0.0625, 0.1875, 0.3125, 0.4375, 0.5625, 0.6875, 0.8125, 0.9375,
};

typedef struct CW_RenderSampleSum {
    uint32_t b, g, r, a;
} CW_RenderSampleSum;

typedef bool (*CW_RenderInsideFn)(double x, double y, const void* shape);

typedef struct CW_RenderPointShape {
    double x, y, half_size;
} CW_RenderPointShape;

typedef struct CW_RenderSegmentShape {
    double origin_x, origin_y;
    double unit_x, unit_y;
    double start, end;
    double half_thickness;
} CW_RenderSegmentShape;

typedef struct CW_RenderRingShape {
    double cx, cy;
    double inner_radius, outer_radius;
} CW_RenderRingShape;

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

static void cw_render_accumulate_sample(CW_RenderSampleSum* sum, uint32_t pixel) {
    sum->b += pixel & 0xFFu;
    sum->g += (pixel >> 8) & 0xFFu;
    sum->r += (pixel >> 16) & 0xFFu;
    sum->a += pixel >> 24;
}

static void cw_render_commit_samples(CW_Surface* surface, int x, int y, const CW_RenderSampleSum* sum) {
    const uint32_t half = CW_RENDER_SAMPLE_COUNT / 2;
    const uint32_t b = (sum->b + half) / CW_RENDER_SAMPLE_COUNT;
    const uint32_t g = (sum->g + half) / CW_RENDER_SAMPLE_COUNT;
    const uint32_t r = (sum->r + half) / CW_RENDER_SAMPLE_COUNT;
    const uint32_t a = (sum->a + half) / CW_RENDER_SAMPLE_COUNT;
    if (a != 0) {
        cw_render_put_pixel(surface, x, y, (a << 24) | (r << 16) | (g << 8) | b);
    }
}

static bool cw_render_clip_bounds(
    const CW_Surface* surface,
    double min_x,
    double min_y,
    double max_x,
    double max_y,
    int* left,
    int* top,
    int* right,
    int* bottom) {
    if (!isfinite(min_x) || !isfinite(min_y) || !isfinite(max_x) || !isfinite(max_y)) {
        return false;
    }

    const double clipped_left = fmax(min_x, 0.0);
    const double clipped_top = fmax(min_y, 0.0);
    const double clipped_right = fmin(max_x, (double)surface->w);
    const double clipped_bottom = fmin(max_y, (double)surface->h);
    if (!(clipped_left < clipped_right) || !(clipped_top < clipped_bottom)) {
        return false;
    }

    *left = (int)floor(clipped_left);
    *top = (int)floor(clipped_top);
    *right = (int)ceil(clipped_right) - 1;
    *bottom = (int)ceil(clipped_bottom) - 1;
    if (*left < 0) *left = 0;
    if (*top < 0) *top = 0;
    if (*right >= surface->w) *right = surface->w - 1;
    if (*bottom >= surface->h) *bottom = surface->h - 1;
    return *left <= *right && *top <= *bottom;
}

static void cw_render_rasterize_solid(
    CW_Surface* surface,
    double min_x,
    double min_y,
    double max_x,
    double max_y,
    uint32_t color,
    CW_RenderInsideFn inside,
    const void* shape) {
    int left, top, right, bottom;
    if (color == 0 || !cw_render_clip_bounds(surface, min_x, min_y, max_x, max_y, &left, &top, &right, &bottom)) {
        return;
    }

    for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            CW_RenderSampleSum sum = {0};
            for (int sy = 0; sy < CW_RENDER_SAMPLE_DIM; ++sy) {
                const double py = (double)y + cw_render_sample_offsets[sy];
                for (int sx = 0; sx < CW_RENDER_SAMPLE_DIM; ++sx) {
                    const double px = (double)x + cw_render_sample_offsets[sx];
                    if (inside(px, py, shape)) {
                        cw_render_accumulate_sample(&sum, color);
                    }
                }
            }
            cw_render_commit_samples(surface, x, y, &sum);
        }
    }
}

static bool cw_render_point_inside(double x, double y, const void* data) {
    const CW_RenderPointShape* point = data;
    return fabs(x - point->x) <= point->half_size && fabs(y - point->y) <= point->half_size;
}

static bool cw_render_segment_inside(double x, double y, const void* data) {
    const CW_RenderSegmentShape* segment = data;
    const double rx = x - segment->origin_x;
    const double ry = y - segment->origin_y;
    const double along = rx * segment->unit_x + ry * segment->unit_y;
    const double perpendicular = -rx * segment->unit_y + ry * segment->unit_x;
    return along >= segment->start && along <= segment->end && fabs(perpendicular) <= segment->half_thickness;
}

static bool cw_render_ring_inside(double x, double y, const void* data) {
    const CW_RenderRingShape* ring = data;
    const double dx = x - ring->cx;
    const double dy = y - ring->cy;
    const double distance_squared = dx * dx + dy * dy;
    return distance_squared >= ring->inner_radius * ring->inner_radius &&
           distance_squared <= ring->outer_radius * ring->outer_radius;
}

void cw_render_draw_point(CW_Surface* surface, double x, double y, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    const CW_RenderPointShape point = {
        .x = x,
        .y = y,
        .half_size = 0.5,
    };
    cw_render_rasterize_solid(
        surface, x - point.half_size, y - point.half_size, x + point.half_size, y + point.half_size,
        cw_color_to_pixel(c), cw_render_point_inside, &point);
}

void cw_render_draw_line(CW_Surface* surface, double x1, double y1, double x2, double y2, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    if (!isfinite(x1) || !isfinite(y1) || !isfinite(x2) || !isfinite(y2)) return;
    if (x1 == x2 && y1 == y2) {
        cw_render_draw_point(surface, x1, y1, c);
        return;
    }
    cw_render_draw_bar(surface, x1, y1, x2, y2, 1.0, c);
}

void cw_render_draw_bar(CW_Surface* surface, double x1, double y1, double x2, double y2, double t, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    if (!isfinite(x1) || !isfinite(y1) || !isfinite(x2) || !isfinite(y2) || !isfinite(t) || !(t > 0.0)) {
        return;
    }

    const double dx = x2 - x1;
    const double dy = y2 - y1;
    const double length = sqrt(dx * dx + dy * dy);
    if (!(length > 0.0) || !isfinite(length)) return;

    const double half_t = t * 0.5;
    const CW_RenderSegmentShape segment = {
        .origin_x = x1,
        .origin_y = y1,
        .unit_x = dx / length,
        .unit_y = dy / length,
        .start = 0.0,
        .end = length,
        .half_thickness = half_t,
    };
    cw_render_rasterize_solid(
        surface, fmin(x1, x2) - half_t, fmin(y1, y2) - half_t, fmax(x1, x2) + half_t, fmax(y1, y2) + half_t,
        cw_color_to_pixel(c), cw_render_segment_inside, &segment);
}

void cw_render_draw_circle(CW_Surface* surface, double cx, double cy, double r, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    cw_render_draw_ring(surface, cx, cy, r, 1.0, c);
}

void cw_render_draw_disk(CW_Surface* surface, double cx, double cy, double r, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    if (!isfinite(cx) || !isfinite(cy) || !isfinite(r) || !(r > 0.0)) return;
    const CW_RenderRingShape disk = {
        .cx = cx,
        .cy = cy,
        .inner_radius = 0.0,
        .outer_radius = r,
    };
    cw_render_rasterize_solid(
        surface, cx - r, cy - r, cx + r, cy + r, cw_color_to_pixel(c), cw_render_ring_inside, &disk);
}

void cw_render_draw_ring(CW_Surface* surface, double cx, double cy, double r, double t, CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    if (!isfinite(cx) || !isfinite(cy) || !isfinite(r) || !isfinite(t) || r < 0.0 || !(t > 0.0)) {
        return;
    }

    const CW_RenderRingShape ring = {
        .cx = cx,
        .cy = cy,
        .inner_radius = fmax(0.0, r - t * 0.5),
        .outer_radius = r + t * 0.5,
    };
    cw_render_rasterize_solid(
        surface, cx - ring.outer_radius, cy - ring.outer_radius, cx + ring.outer_radius, cy + ring.outer_radius,
        cw_color_to_pixel(c), cw_render_ring_inside, &ring);
}

void cw_render_draw_arm(
    CW_Surface* surface,
    double cx,
    double cy,
    double gap,
    double length,
    double thickness,
    double angle_deg,
    CW_Color c) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    if (!isfinite(cx) || !isfinite(cy) || !isfinite(gap) || !isfinite(length) || !isfinite(thickness) ||
        !isfinite(angle_deg) || gap < 0.0 || length <= gap || !(thickness > 0.0)) {
        return;
    }

    const double angle = angle_deg * 3.14159265358979323846 / 180.0;
    const double unit_x = cos(angle);
    const double unit_y = -sin(angle);
    const double half_t = thickness * 0.5;
    const double near_x = cx + gap * unit_x;
    const double near_y = cy + gap * unit_y;
    const double far_x = cx + length * unit_x;
    const double far_y = cy + length * unit_y;
    const CW_RenderSegmentShape arm = {
        .origin_x = cx,
        .origin_y = cy,
        .unit_x = unit_x,
        .unit_y = unit_y,
        .start = gap,
        .end = length,
        .half_thickness = half_t,
    };
    cw_render_rasterize_solid(
        surface, fmin(near_x, far_x) - half_t, fmin(near_y, far_y) - half_t, fmax(near_x, far_x) + half_t,
        fmax(near_y, far_y) + half_t, cw_color_to_pixel(c), cw_render_segment_inside, &arm);
}

void cw_render_draw_cross(CW_Surface* surface, const CW_Cross* cross) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL && cross != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);

    const double cc_x = (double)surface->w * 0.5 + (double)cross->cross_x;
    const double cc_y = (double)surface->h * 0.5 + (double)cross->cross_y;

    if (cross->image.pixels != NULL) {
        const double image_width =
            (double)cross->image.w * (double)cross->image_scale_x / 100.0;
        const double image_height =
            (double)cross->image.h * (double)cross->image_scale_y / 100.0;
        const double image_x =
            (double)surface->w * 0.5 + (double)cross->image_x - image_width * 0.5;
        const double image_y =
            (double)surface->h * 0.5 + (double)cross->image_y - image_height * 0.5;
        cw_render_draw_image(
            surface, &cross->image, image_x, image_y, image_width, image_height);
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
                (double)cross->angle_deg + (double)i * 90.0, cross->arms.color);
        }
    }

    if (cross->outer_ring.enabled) {
        cw_render_draw_ring(
            surface, cc_x, cc_y, cross->outer_ring.radius, cross->outer_ring.thickness, cross->outer_ring.color);
    }
}

void cw_render_draw_image(
    CW_Surface* surface, const CW_Image* img, double x, double y, double width, double height) {
    CW_DEBUG(surface != NULL && surface->pixels != NULL);
    CW_DEBUG(surface->w > 0 && surface->h > 0);
    CW_DEBUG(img != NULL && img->pixels != NULL);
    CW_DEBUG(img->w > 0 && img->h > 0);
    if (img == NULL || img->pixels == NULL || img->w <= 0 || img->h <= 0 ||
        !isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) ||
        !(width > 0.0) || !(height > 0.0)) {
        return;
    }

    const double max_x = x + width;
    const double max_y = y + height;
    int left, top, right, bottom;
    if (!cw_render_clip_bounds(surface, x, y, max_x, max_y, &left, &top, &right, &bottom)) {
        return;
    }

    for (int py = top; py <= bottom; ++py) {
        for (int px = left; px <= right; ++px) {
            CW_RenderSampleSum sum = {0};
            for (int sy = 0; sy < CW_RENDER_SAMPLE_DIM; ++sy) {
                const double sample_y = (double)py + cw_render_sample_offsets[sy];
                const double image_y = sample_y - y;
                if (image_y < 0.0 || image_y >= height) continue;
                const int source_y = (int)floor(image_y * (double)img->h / height);
                if (source_y < 0 || source_y >= img->h) continue;

                for (int sx = 0; sx < CW_RENDER_SAMPLE_DIM; ++sx) {
                    const double sample_x = (double)px + cw_render_sample_offsets[sx];
                    const double image_x = sample_x - x;
                    if (image_x < 0.0 || image_x >= width) continue;
                    const int source_x = (int)floor(image_x * (double)img->w / width);
                    if (source_x < 0 || source_x >= img->w) continue;
                    cw_render_accumulate_sample(
                        &sum, img->pixels[(size_t)source_y * (size_t)img->w + (size_t)source_x]);
                }
            }
            cw_render_commit_samples(surface, px, py, &sum);
        }
    }
}
