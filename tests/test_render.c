#include "cw_render.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

static uint32_t pixel_at(const CW_Surface* surface, int x, int y) {
    return surface->pixels[(size_t)y * (size_t)surface->w + (size_t)x];
}

static bool surfaces_equal(const CW_Surface* left, const CW_Surface* right) {
    if (left->w != right->w || left->h != right->h) return false;
    return memcmp(left->pixels, right->pixels, sizeof(uint32_t) * (size_t)left->w * (size_t)left->h) == 0;
}

static bool pixels_close(uint32_t left, uint32_t right, unsigned tolerance) {
    for (int shift = 0; shift <= 24; shift += 8) {
        const unsigned left_channel = (left >> shift) & 0xFFu;
        const unsigned right_channel = (right >> shift) & 0xFFu;
        const unsigned difference =
            left_channel > right_channel ? left_channel - right_channel : right_channel - left_channel;
        if (difference > tolerance) return false;
    }
    return true;
}

static int test_pixel_format_and_alpha_blending(void) {
    uint32_t pixels[12];
    for (int i = 0; i < 12; ++i) pixels[i] = UINT32_C(0xDEADBEEF);
    CW_Surface surface = {pixels, 4, 3};

    cw_render_clear(&surface);
    for (int i = 0; i < 12; ++i) CHECK(pixels[i] == 0);

    const CW_Color red = {255, 0, 0, 255};
    const CW_Color half_red = {255, 0, 0, 128};
    const CW_Color transparent = {255, 255, 255, 0};
    const CW_Color channels = {1, 2, 3, 255};

    cw_render_draw_point(&surface, 0.5, 0.5, red);
    cw_render_draw_point(&surface, 1.5, 0.5, half_red);
    cw_render_draw_point(&surface, 2.5, 0.5, transparent);
    cw_render_draw_point(&surface, 3.5, 0.5, channels);
    CHECK(pixels[0] == UINT32_C(0xFFFF0000));
    CHECK(pixels[1] == UINT32_C(0x80800000));
    CHECK(pixels[2] == 0);
    CHECK(pixels[3] == UINT32_C(0xFF010203));

    uint32_t blend_pixels[2] = {0};
    CW_Surface blend = {blend_pixels, 2, 1};
    const CW_Color blue = {0, 0, 255, 255};

    cw_render_draw_point(&blend, 0.5, 0.5, blue);
    CHECK(blend_pixels[0] == UINT32_C(0xFF0000FF));
    cw_render_draw_point(&blend, 0.5, 0.5, transparent);
    CHECK(blend_pixels[0] == UINT32_C(0xFF0000FF));
    cw_render_draw_point(&blend, 0.5, 0.5, half_red);
    CHECK(blend_pixels[0] == UINT32_C(0xFF80007F));
    cw_render_draw_point(&blend, 0.5, 0.5, half_red);
    CHECK(blend_pixels[0] == UINT32_C(0xFFC0003F));
    cw_render_draw_point(&blend, 0.5, 0.5, red);
    CHECK(blend_pixels[0] == UINT32_C(0xFFFF0000));
    CHECK(blend_pixels[1] == 0);
    return 0;
}

static int test_continuous_coverage_and_clipping(void) {
    const CW_Color red = {255, 0, 0, 255};
    uint32_t pixels[16] = {0};
    CW_Surface surface = {pixels, 4, 4};

    cw_render_draw_point(&surface, 0.0, 0.0, red);
    CHECK(pixel_at(&surface, 0, 0) == UINT32_C(0x40400000));
    CHECK(pixel_at(&surface, 1, 0) == 0);
    CHECK(pixel_at(&surface, 0, 1) == 0);

    cw_render_clear(&surface);
    cw_render_draw_point(&surface, 4.5, 0.0, red);
    cw_render_draw_point(&surface, NAN, 1.0, red);
    cw_render_draw_point(&surface, INFINITY, 1.0, red);
    for (int i = 0; i < 16; ++i) CHECK(pixels[i] == 0);

    uint32_t reference_pixels[16 * 16] = {0};
    uint32_t clipped_pixels[10 * 10] = {0};
    CW_Surface reference = {reference_pixels, 16, 16};
    CW_Surface clipped = {clipped_pixels, 10, 10};
    cw_render_draw_disk(&reference, 8.25, 8.75, 4.5, red);
    cw_render_draw_disk(&clipped, 8.25, 8.75, 4.5, red);
    for (int y = 0; y < clipped.h; ++y) {
        for (int x = 0; x < clipped.w; ++x) {
            CHECK(pixel_at(&clipped, x, y) == pixel_at(&reference, x, y));
        }
    }
    return 0;
}

static int test_lines_and_bars(void) {
    const CW_Color color = {255, 0, 0, 255};
    uint32_t line_pixels[9 * 7] = {0};
    uint32_t bar_pixels[9 * 7] = {0};
    uint32_t reverse_pixels[9 * 7] = {0};
    CW_Surface line = {line_pixels, 9, 7};
    CW_Surface bar = {bar_pixels, 9, 7};
    CW_Surface reverse = {reverse_pixels, 9, 7};

    cw_render_draw_line(&line, 1.25, 1.5, 7.75, 5.25, color);
    cw_render_draw_bar(&bar, 1.25, 1.5, 7.75, 5.25, 1.0, color);
    cw_render_draw_bar(&reverse, 7.75, 5.25, 1.25, 1.5, 1.0, color);
    CHECK(surfaces_equal(&line, &bar));
    CHECK(surfaces_equal(&bar, &reverse));

    uint32_t thick_pixels[9 * 5] = {0};
    CW_Surface thick = {thick_pixels, 9, 5};
    cw_render_draw_bar(&thick, 1.0, 1.5, 6.0, 1.5, 2.0, color);
    for (int x = 1; x < 6; ++x) {
        CHECK(pixel_at(&thick, x, 0) == UINT32_C(0x80800000));
        CHECK(pixel_at(&thick, x, 1) == UINT32_C(0xFFFF0000));
        CHECK(pixel_at(&thick, x, 2) == UINT32_C(0x80800000));
    }
    CHECK(pixel_at(&thick, 0, 1) == 0);
    CHECK(pixel_at(&thick, 6, 1) == 0);

    uint32_t degenerate_pixels[9] = {0};
    CW_Surface degenerate = {degenerate_pixels, 3, 3};
    cw_render_draw_line(&degenerate, 1.5, 1.5, 1.5, 1.5, color);
    CHECK(pixel_at(&degenerate, 1, 1) == UINT32_C(0xFFFF0000));
    cw_render_clear(&degenerate);
    cw_render_draw_bar(&degenerate, 1.5, 1.5, 1.5, 1.5, 2.0, color);
    for (int i = 0; i < 9; ++i) CHECK(degenerate_pixels[i] == 0);
    return 0;
}

static int test_circles_disks_and_rings(void) {
    const CW_Color color = {0, 255, 0, 255};

    uint32_t circle_pixels[16 * 16] = {0};
    uint32_t ring_pixels[16 * 16] = {0};
    CW_Surface circle = {circle_pixels, 16, 16};
    CW_Surface ring = {ring_pixels, 16, 16};
    cw_render_draw_circle(&circle, 8.0, 8.0, 5.5, color);
    cw_render_draw_ring(&ring, 8.0, 8.0, 5.5, 1.0, color);
    CHECK(surfaces_equal(&circle, &ring));

    uint32_t disk_pixels[16 * 16] = {0};
    uint32_t filled_ring_pixels[16 * 16] = {0};
    CW_Surface disk = {disk_pixels, 16, 16};
    CW_Surface filled_ring = {filled_ring_pixels, 16, 16};
    cw_render_draw_disk(&disk, 8.0, 8.0, 11.0, color);
    cw_render_draw_ring(&filled_ring, 8.0, 8.0, 5.5, 11.0, color);
    CHECK(surfaces_equal(&disk, &filled_ring));

    bool saw_partial_coverage = false;
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            CHECK(pixel_at(&ring, x, y) == pixel_at(&ring, 15 - x, 15 - y));
            CHECK(pixel_at(&ring, x, y) == pixel_at(&ring, 15 - x, y));
            const unsigned alpha = pixel_at(&ring, x, y) >> 24;
            if (alpha != 0 && alpha != 255) saw_partial_coverage = true;
        }
    }
    CHECK(saw_partial_coverage);
    CHECK(pixel_at(&ring, 8, 8) == 0);

    uint32_t small_pixels[9] = {0};
    CW_Surface small = {small_pixels, 3, 3};
    cw_render_draw_circle(&small, 1.5, 1.5, 0.0, color);
    CHECK(pixel_at(&small, 1, 1) == UINT32_C(0xCF00CF00));
    CHECK(pixel_at(&small, 0, 0) == 0);

    cw_render_clear(&small);
    cw_render_draw_disk(&small, 1.5, 1.5, 0.0, color);
    cw_render_draw_ring(&small, 1.5, 1.5, -1.0, 2.0, color);
    cw_render_draw_ring(&small, 1.5, 1.5, 2.0, 0.0, color);
    for (int i = 0; i < 9; ++i) CHECK(small_pixels[i] == 0);
    return 0;
}

static int test_arms_and_cross(void) {
    const CW_Color color = {255, 0, 0, 255};
    uint32_t arm_pixels[9 * 9] = {0};
    CW_Surface arm = {arm_pixels, 9, 9};

    cw_render_draw_arm(&arm, 4.5, 4.5, 0.5, 3.5, 1.0, 0.0, color);
    CHECK(pixel_at(&arm, 5, 4) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&arm, 6, 4) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&arm, 7, 4) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&arm, 4, 4) == 0);

    cw_render_clear(&arm);
    cw_render_draw_arm(&arm, 4.5, 4.5, 0.5, 3.5, 1.0, 90.0, color);
    CHECK(pixel_at(&arm, 4, 1) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&arm, 4, 2) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&arm, 4, 3) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&arm, 4, 4) == 0);

    cw_render_clear(&arm);
    cw_render_draw_arm(&arm, 4.5, 4.5, -1.0, 4.0, 1.0, 0.0, color);
    cw_render_draw_arm(&arm, 4.5, 4.5, 2.0, 2.0, 1.0, 0.0, color);
    cw_render_draw_arm(&arm, 4.5, 4.5, 1.0, 4.0, 0.0, 0.0, color);
    for (int i = 0; i < 9 * 9; ++i) CHECK(arm_pixels[i] == 0);

    CW_Cross cross = {0};
    cross.arms.enabled = true;
    cross.arms.right = true;
    cross.arms.up = true;
    cross.arms.left = true;
    cross.arms.down = true;
    cross.arms.gap = 3;
    cross.arms.length = 8;
    cross.arms.thickness = 1;
    cross.arms.color = color;
    cross.angle_deg = 30;

    uint32_t cross_pixels[31 * 31] = {0};
    CW_Surface crosshair = {cross_pixels, 31, 31};
    cw_render_draw_cross(&crosshair, &cross);
    for (int y = 0; y < 31; ++y) {
        for (int x = 0; x < 31; ++x) {
            CHECK(pixels_close(pixel_at(&crosshair, x, y), pixel_at(&crosshair, 30 - x, 30 - y), 1));
        }
    }

    uint32_t image_pixels[5 * 5];
    for (int i = 0; i < 5 * 5; ++i) image_pixels[i] = UINT32_C(0xFF0000FF);

    CW_Cross composed = {0};
    composed.inner_ring.enabled = true;
    composed.inner_ring.radius = 0;
    composed.inner_ring.thickness = 2;
    composed.inner_ring.color = color;
    composed.cross_x = 1;
    composed.cross_y = 0;
    composed.image = (CW_Image){image_pixels, 5, 5};
    composed.image_x = 1;
    composed.image_y = 0;
    composed.image_scale_x = 100;
    composed.image_scale_y = 100;

    uint32_t composed_pixels[9 * 9] = {0};
    CW_Surface surface = {composed_pixels, 9, 9};
    cw_render_draw_cross(&surface, &composed);
    CHECK(pixel_at(&surface, 5, 4) == UINT32_C(0xFFFF0000));
    CHECK(pixel_at(&surface, 3, 3) == UINT32_C(0xFF0000FF));
    CHECK(pixel_at(&surface, 0, 0) == 0);
    return 0;
}

static int test_image_sampling(void) {
    uint32_t image_pixels[2] = {
        UINT32_C(0xFFFF0000),
        UINT32_C(0xFF0000FF),
    };
    const CW_Image image = {image_pixels, 2, 1};

    uint32_t aligned_pixels[3] = {0};
    CW_Surface aligned = {aligned_pixels, 3, 1};
    cw_render_draw_image(&aligned, &image, 0.0, 0.0, 2.0, 1.0);
    CHECK(aligned_pixels[0] == image_pixels[0]);
    CHECK(aligned_pixels[1] == image_pixels[1]);
    CHECK(aligned_pixels[2] == 0);

    uint32_t shifted_pixels[3] = {0};
    CW_Surface shifted = {shifted_pixels, 3, 1};
    cw_render_draw_image(&shifted, &image, 0.25, 0.0, 2.0, 1.0);
    CHECK(shifted_pixels[0] == UINT32_C(0xBFBF0000));
    CHECK(shifted_pixels[1] == UINT32_C(0xFF4000BF));
    CHECK(shifted_pixels[2] == UINT32_C(0x40000040));

    uint32_t clipped_pixels[1] = {0};
    CW_Surface clipped = {clipped_pixels, 1, 1};
    cw_render_draw_image(&clipped, &image, NAN, 0.0, 2.0, 1.0);
    CHECK(clipped_pixels[0] == 0);

    uint32_t upscaled_pixels[4] = {0};
    CW_Surface upscaled = {upscaled_pixels, 4, 1};
    cw_render_draw_image(&upscaled, &image, 0.0, 0.0, 4.0, 1.0);
    CHECK(upscaled_pixels[0] == image_pixels[0]);
    CHECK(upscaled_pixels[1] == image_pixels[0]);
    CHECK(upscaled_pixels[2] == image_pixels[1]);
    CHECK(upscaled_pixels[3] == image_pixels[1]);

    uint32_t downscaled_pixels[1] = {0};
    CW_Surface downscaled = {downscaled_pixels, 1, 1};
    cw_render_draw_image(&downscaled, &image, 0.0, 0.0, 1.0, 1.0);
    CHECK(downscaled_pixels[0] == UINT32_C(0xFF800080));

    uint32_t stretched_pixels[4] = {0};
    CW_Surface stretched = {stretched_pixels, 2, 2};
    cw_render_draw_image(&stretched, &image, 0.0, 0.0, 2.0, 2.0);
    for (int y = 0; y < 2; ++y) {
        CHECK(pixel_at(&stretched, 0, y) == image_pixels[0]);
        CHECK(pixel_at(&stretched, 1, y) == image_pixels[1]);
    }

    uint32_t single_pixel[1] = {UINT32_C(0xFF0000FF)};
    CW_Cross scaled = {0};
    scaled.image = (CW_Image){single_pixel, 1, 1};
    scaled.image_scale_x = 200;
    scaled.image_scale_y = 100;
    uint32_t cross_pixels[6 * 3] = {0};
    CW_Surface cross_surface = {cross_pixels, 6, 3};
    cw_render_draw_cross(&cross_surface, &scaled);
    CHECK(pixel_at(&cross_surface, 2, 1) == single_pixel[0]);
    CHECK(pixel_at(&cross_surface, 3, 1) == single_pixel[0]);
    CHECK(pixel_at(&cross_surface, 1, 1) == 0);
    CHECK(pixel_at(&cross_surface, 4, 1) == 0);
    return 0;
}

int main(void) {
    if (test_pixel_format_and_alpha_blending() != 0) return 1;
    if (test_continuous_coverage_and_clipping() != 0) return 1;
    if (test_lines_and_bars() != 0) return 1;
    if (test_circles_disks_and_rings() != 0) return 1;
    if (test_arms_and_cross() != 0) return 1;
    if (test_image_sampling() != 0) return 1;
    return 0;
}
