#include "cw_render.h"

#include <math.h>
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static int pixel_at(const CW_Surface* surface, int x, int y) {
    return surface->pixels[y * surface->w + x] != 0;
}

static int test_clear_and_pixel_format(void) {
    uint32_t pixels[12];
    for (int i = 0; i < 12; ++i) pixels[i] = UINT32_C(0xDEADBEEF);
    CW_Surface surface = {pixels, 4, 3};

    cw_render_clear(&surface);
    for (int i = 0; i < 12; ++i) CHECK(pixels[i] == 0);

    const CW_Color red = {255, 0, 0, 255};
    const CW_Color half_red = {255, 0, 0, 128};
    const CW_Color transparent = {255, 255, 255, 0};
    const CW_Color channels = {1, 2, 3, 255};

    cw_render_draw_point(&surface, 0, 0, red);
    cw_render_draw_point(&surface, 1, 0, half_red);
    cw_render_draw_point(&surface, 2, 0, transparent);
    cw_render_draw_point(&surface, 3, 0, channels);
    CHECK(pixels[0] == UINT32_C(0xFFFF0000));
    CHECK(pixels[1] == UINT32_C(0x80800000));
    CHECK(pixels[2] == UINT32_C(0x00000000));
    CHECK(pixels[3] == UINT32_C(0xFF010203));
    return 0;
}

static int test_point_clipping(void) {
    uint32_t pixels[25];
    for (int i = 0; i < 25; ++i) pixels[i] = UINT32_C(0xA5A5A5A5);
    CW_Surface surface = {pixels, 5, 5};
    const CW_Color color = {10, 20, 30, 255};

    cw_render_draw_point(&surface, -1, 0, color);
    cw_render_draw_point(&surface, 5, 0, color);
    cw_render_draw_point(&surface, 0, -1, color);
    cw_render_draw_point(&surface, 0, 5, color);
    for (int i = 0; i < 25; ++i) CHECK(pixels[i] == UINT32_C(0xA5A5A5A5));

    cw_render_draw_point(&surface, 4, 4, color);
    CHECK(pixels[24] == UINT32_C(0xFF0A141E));
    return 0;
}

static int test_alpha_blending(void) {
    uint32_t pixels[2] = {0};
    CW_Surface surface = {pixels, 2, 1};
    const CW_Color blue = {0, 0, 255, 255};
    const CW_Color opaque_red = {255, 0, 0, 255};
    const CW_Color half_red = {255, 0, 0, 128};
    const CW_Color transparent = {255, 255, 255, 0};

    cw_render_draw_point(&surface, 0, 0, blue);
    CHECK(pixels[0] == UINT32_C(0xFF0000FF));

    cw_render_draw_point(&surface, 0, 0, transparent);
    CHECK(pixels[0] == UINT32_C(0xFF0000FF));

    cw_render_draw_point(&surface, 1, 0, half_red);
    CHECK(pixels[1] == UINT32_C(0x80800000));

    cw_render_draw_point(&surface, 0, 0, half_red);
    CHECK(pixels[0] == UINT32_C(0xFF80007F));

    cw_render_draw_point(&surface, 0, 0, half_red);
    CHECK(pixels[0] == UINT32_C(0xFFC0003F));

    cw_render_draw_point(&surface, 0, 0, opaque_red);
    CHECK(pixels[0] == UINT32_C(0xFFFF0000));
    return 0;
}

static int test_line_directions(void) {
    const int expected_horizontal[5] = {1, 1, 1, 1, 1};
    const int expected_vertical[5] = {1, 1, 1, 1, 1};
    const int expected_diagonal[25] = {
        0, 0, 0, 0, 1,
        0, 0, 0, 1, 0,
        0, 0, 1, 0, 0,
        0, 1, 0, 0, 0,
        1, 0, 0, 0, 0,
    };
    const int expected_shallow[30] = {
        1, 1, 0, 0, 0, 0,
        0, 0, 1, 1, 0, 0,
        0, 0, 0, 0, 1, 1,
        0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0,
    };
    const CW_Color color = {255, 0, 0, 255};

    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_line(&surface, 0, 2, 4, 2, color);
        for (int x = 0; x < 5; ++x) CHECK(pixel_at(&surface, x, 2) == expected_horizontal[x]);
        for (int y = 0; y < 5; ++y)
            if (y != 2) CHECK(pixel_at(&surface, 2, y) == 0);
    }
    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_line(&surface, 2, 0, 2, 4, color);
        for (int y = 0; y < 5; ++y) CHECK(pixel_at(&surface, 2, y) == expected_vertical[y]);
    }
    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_line(&surface, 0, 4, 4, 0, color);
        for (int i = 0; i < 25; ++i) CHECK((pixels[i] != 0) == expected_diagonal[i]);
    }
    {
        uint32_t pixels[30] = {0};
        CW_Surface surface = {pixels, 6, 5};
        cw_render_draw_line(&surface, 0, 0, 5, 2, color);
        for (int i = 0; i < 30; ++i) CHECK((pixels[i] != 0) == expected_shallow[i]);
    }
    return 0;
}

static int test_all_grid_lines(void) {
    const CW_Color color = {255, 0, 0, 255};
    for (int x1 = 0; x1 < 8; ++x1) {
        for (int y1 = 0; y1 < 8; ++y1) {
            for (int x2 = 0; x2 < 8; ++x2) {
                for (int y2 = 0; y2 < 8; ++y2) {
                    uint32_t pixels[64] = {0};
                    CW_Surface surface = {pixels, 8, 8};
                    cw_render_draw_line(&surface, x1, y1, x2, y2, color);

                    const int dx = x1 > x2 ? x1 - x2 : x2 - x1;
                    const int dy = y1 > y2 ? y1 - y2 : y2 - y1;
                    const int expected_count = (dx > dy ? dx : dy) + 1;
                    int count = 0;
                    for (int i = 0; i < 64; ++i) count += pixels[i] != 0;
                    CHECK(count == expected_count);
                    CHECK(pixels[y1 * 8 + x1] != 0);
                    CHECK(pixels[y2 * 8 + x2] != 0);
                }
            }
        }
    }
    return 0;
}

static int bar_pixel_expected(int x, int y, int x1, int y1, int x2, int y2, int t) {
    if (t <= 1 || (x1 == x2 && y1 == y2)) return 0;
    if (x2 < x1 || (x2 == x1 && y2 < y1)) {
        const int swap_x = x1;
        const int swap_y = y1;
        x1 = x2;
        y1 = y2;
        x2 = swap_x;
        y2 = swap_y;
    }

    const double dx = (double)x2 - x1;
    const double dy = (double)y2 - y1;
    const double length = sqrt(dx * dx + dy * dy);
    const double rx = (double)x - x1;
    const double ry = (double)y - y1;
    const double along = (rx * dx + ry * dy) / length;
    const double perp = (-rx * dy + ry * dx) / length;
    return along >= 0.0 && along <= length && perp >= -t * 0.5 && perp < t * 0.5;
}

static int test_bars(void) {
    const CW_Color color = {255, 0, 0, 255};

    for (int t = 0; t >= -2; --t) {
        uint32_t pixels[25];
        for (int i = 0; i < 25; ++i) pixels[i] = UINT32_C(0xA5A5A5A5);
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_bar(&surface, 0, 0, 4, 4, t, color);
        for (int i = 0; i < 25; ++i) CHECK(pixels[i] == UINT32_C(0xA5A5A5A5));
    }

    for (int x1 = 0; x1 < 8; ++x1) {
        for (int y1 = 0; y1 < 8; ++y1) {
            for (int x2 = 0; x2 < 8; ++x2) {
                for (int y2 = 0; y2 < 8; ++y2) {
                    uint32_t line_pixels[64] = {0};
                    uint32_t bar_pixels[64] = {0};
                    CW_Surface line_surface = {line_pixels, 8, 8};
                    CW_Surface bar_surface = {bar_pixels, 8, 8};
                    cw_render_draw_line(&line_surface, x1, y1, x2, y2, color);
                    cw_render_draw_bar(&bar_surface, x1, y1, x2, y2, 1, color);
                    for (int i = 0; i < 64; ++i) {
                        CHECK((line_pixels[i] != 0) == (bar_pixels[i] != 0));
                    }
                }
            }
        }
    }

    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_bar(&surface, 2, 2, 2, 2, 2, color);
        for (int i = 0; i < 25; ++i) CHECK(pixels[i] == 0);
        cw_render_draw_bar(&surface, 2, 2, 2, 2, 1, color);
        CHECK(pixels[12] == UINT32_C(0xFFFF0000));
    }

    {
        uint32_t pixels[49] = {0};
        CW_Surface surface = {pixels, 7, 7};
        cw_render_draw_bar(&surface, 1, 3, 5, 3, 2, color);
        for (int y = 0; y < 7; ++y) {
            for (int x = 0; x < 7; ++x) {
                const int expected = y == 2 || y == 3;
                CHECK((pixels[y * 7 + x] != 0) == (expected && x >= 1 && x <= 5));
            }
        }
    }

    {
        struct {
            int x1, y1, x2, y2;
        } cases[] = {
            {3, 5, 9, 5},
            {5, 3, 5, 9},
            {3, 3, 9, 9},
            {3, 5, 9, 7},
            {4, 3, 7, 9},
        };
        for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            for (int t = 2; t <= 5; ++t) {
                uint32_t forward[169] = {0};
                uint32_t reverse[169] = {0};
                CW_Surface forward_surface = {forward, 13, 13};
                CW_Surface reverse_surface = {reverse, 13, 13};
                cw_render_draw_bar(
                    &forward_surface, cases[i].x1, cases[i].y1, cases[i].x2, cases[i].y2, t, color);
                cw_render_draw_bar(
                    &reverse_surface, cases[i].x2, cases[i].y2, cases[i].x1, cases[i].y1, t, color);

                for (int y = 0; y < 13; ++y) {
                    for (int x = 0; x < 13; ++x) {
                        const int expected = bar_pixel_expected(
                            x, y, cases[i].x1, cases[i].y1, cases[i].x2, cases[i].y2, t);
                        const int forward_set = forward[y * 13 + x] != 0;
                        const int reverse_set = reverse[y * 13 + x] != 0;
                        CHECK(forward_set == expected);
                        CHECK(reverse_set == expected);
                    }
                }
            }
        }
    }

    {
        uint32_t reference_pixels[32 * 32] = {0};
        CW_Surface reference = {reference_pixels, 32, 32};
        cw_render_draw_bar(&reference, 10, 8, 20, 12, 5, color);

        uint32_t clipped_pixels[64] = {0};
        CW_Surface clipped = {clipped_pixels, 8, 8};
        cw_render_draw_bar(&clipped, 2, 0, 12, 4, 5, color);
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                CHECK((clipped_pixels[y * 8 + x] != 0) ==
                    (reference_pixels[(y + 8) * 32 + (x + 8)] != 0));
            }
        }
    }
    return 0;
}

static int arm_pixel_expected(
    int x, int y, int cx, int cy, int gap, int length, int t, double angle_deg) {
    const double angle = angle_deg * 3.14159265358979323846 / 180.0;
    const double unit_x = cos(angle);
    const double unit_y = -sin(angle);
    const double rx = (double)x - cx;
    const double ry = (double)y - cy;
    const double along = rx * unit_x + ry * unit_y;
    const double perp = -rx * unit_y + ry * unit_x;
    return along >= gap && along <= length && perp >= -t * 0.5 && perp < t * 0.5;
}

static int test_arms(void) {
    const CW_Color color = {255, 0, 0, 255};

    {
        uint32_t pixels[81];
        for (int i = 0; i < 81; ++i) pixels[i] = UINT32_C(0xA5A5A5A5);
        CW_Surface surface = {pixels, 9, 9};
        cw_render_draw_arm(&surface, 4, 4, -1, 4, 1, 0.0, color);
        cw_render_draw_arm(&surface, 4, 4, 2, 2, 1, 0.0, color);
        cw_render_draw_arm(&surface, 4, 4, 1, 4, 0, 0.0, color);
        for (int i = 0; i < 81; ++i) CHECK(pixels[i] == UINT32_C(0xA5A5A5A5));
    }

    {
        uint32_t pixels[81] = {0};
        CW_Surface surface = {pixels, 9, 9};
        cw_render_draw_arm(&surface, 4, 4, 1, 4, 1, 0.0, color);
        for (int y = 0; y < 9; ++y) {
            for (int x = 0; x < 9; ++x) {
                CHECK((pixels[y * 9 + x] != 0) == (y == 4 && x >= 5 && x <= 8));
            }
        }
        cw_render_clear(&surface);
        cw_render_draw_arm(&surface, 4, 4, 1, 4, 1, 90.0, color);
        for (int y = 0; y < 9; ++y) {
            for (int x = 0; x < 9; ++x) {
                CHECK((pixels[y * 9 + x] != 0) == (x == 4 && y >= 0 && y <= 3));
            }
        }
    }

    {
        uint32_t pixels[81] = {0};
        CW_Surface surface = {pixels, 9, 9};
        cw_render_draw_arm(&surface, 4, 4, 1, 4, 2, 0.0, color);
        for (int y = 0; y < 9; ++y) {
            for (int x = 0; x < 9; ++x) {
                const int expected = x >= 5 && x <= 8 && (y == 3 || y == 4);
                CHECK((pixels[y * 9 + x] != 0) == expected);
            }
        }
    }

    {
        const CW_Color half_red = {255, 0, 0, 128};
        uint32_t pixels[21 * 21] = {0};
        CW_Surface surface = {pixels, 21, 21};
        cw_render_draw_arm(&surface, 10, 10, 3, 8, 2, 30.0, half_red);
        int count = 0;
        for (int y = 0; y < 21; ++y) {
            for (int x = 0; x < 21; ++x) {
                const int expected = arm_pixel_expected(x, y, 10, 10, 3, 8, 2, 30.0);
                CHECK((pixels[y * 21 + x] != 0) == expected);
                if (expected) {
                    CHECK(pixels[y * 21 + x] == UINT32_C(0x80800000));
                    ++count;
                }
            }
        }
        CHECK(count > 0);
    }

    {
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

        uint32_t pixels[31 * 31] = {0};
        CW_Surface surface = {pixels, 31, 31};
        cw_render_draw_cross(&surface, &cross);
        for (int y = 0; y < 31; ++y) {
            for (int x = 0; x < 31; ++x) {
                CHECK(pixels[y * 31 + x] == pixels[(30 - y) * 31 + (30 - x)]);
            }
        }
    }
    return 0;
}

static int test_cross_composition_and_coordinates(void) {
    uint32_t image_pixels[3 * 3];
    for (int i = 0; i < 3 * 3; ++i) image_pixels[i] = UINT32_C(0xFF0000FF);

    CW_Cross cross = {0};
    cross.inner_ring.enabled = true;
    cross.inner_ring.radius = 0;
    cross.inner_ring.thickness = 1;
    cross.inner_ring.color = (CW_Color){255, 0, 0, 255};
    cross.cross_x = 1;
    cross.cross_y = 0;
    cross.image = (CW_Image){image_pixels, 3, 3};
    cross.image_x = 4;
    cross.image_y = 3;

    uint32_t pixels[9 * 9] = {0};
    CW_Surface surface = {pixels, 9, 9};
    cw_render_draw_cross(&surface, &cross);

    CHECK(pixels[4 * 9 + 5] == UINT32_C(0xFFFF0000));
    CHECK(pixels[3 * 9 + 4] == UINT32_C(0xFF0000FF));
    CHECK(pixels[0] == 0);
    return 0;
}

static int test_midpoint_circle_and_disk(void) {
    const CW_Color color = {0, 255, 0, 255};

    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_circle(&surface, 2, 2, 1, color);
        CHECK(pixel_at(&surface, 2, 1) == 1);
        CHECK(pixel_at(&surface, 1, 2) == 1);
        CHECK(pixel_at(&surface, 2, 2) == 0);
        CHECK(pixel_at(&surface, 3, 2) == 1);
        CHECK(pixel_at(&surface, 2, 3) == 1);
        CHECK(pixels[0] == 0);
    }
    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_disk(&surface, 2, 2, 1, color);
        const int expected[25] = {
            0, 0, 0, 0, 0,
            0, 0, 1, 0, 0,
            0, 1, 1, 1, 0,
            0, 0, 1, 0, 0,
            0, 0, 0, 0, 0,
        };
        for (int i = 0; i < 25; ++i) CHECK((pixels[i] != 0) == expected[i]);
    }
    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_disk(&surface, 2, 2, 2, color);
        const int expected[25] = {
            0, 1, 1, 1, 0,
            1, 1, 1, 1, 1,
            1, 1, 1, 1, 1,
            1, 1, 1, 1, 1,
            0, 1, 1, 1, 0,
        };
        for (int i = 0; i < 25; ++i) CHECK((pixels[i] != 0) == expected[i]);
    }
    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_circle(&surface, 2, 2, 0, color);
        cw_render_draw_disk(&surface, 2, 2, 0, color);
        CHECK(pixels[12] != 0);
        cw_render_clear(&surface);
        cw_render_draw_circle(&surface, 2, 2, -1, color);
        cw_render_draw_disk(&surface, 2, 2, -1, color);
        for (int i = 0; i < 25; ++i) CHECK(pixels[i] == 0);
    }
    return 0;
}

static int test_midpoint_ring(void) {
    const CW_Color color = {0, 255, 0, 255};
    const int expected_counts[6] = {28, 52, 92, 116, 156, 168};

    for (int r = 0; r <= 10; ++r) {
        uint32_t circle_pixels[21 * 21] = {0};
        uint32_t ring_pixels[21 * 21] = {0};
        CW_Surface circle_surface = {circle_pixels, 21, 21};
        CW_Surface ring_surface = {ring_pixels, 21, 21};
        cw_render_draw_circle(&circle_surface, 10, 10, r, color);
        cw_render_draw_ring(&ring_surface, 10, 10, r, 1, color);
        for (int i = 0; i < 21 * 21; ++i) {
            CHECK((circle_pixels[i] != 0) == (ring_pixels[i] != 0));
        }
    }

    for (int t = 1; t <= 6; ++t) {
        uint32_t pixels[17 * 17] = {0};
        CW_Surface surface = {pixels, 17, 17};
        cw_render_draw_ring(&surface, 8, 8, 5, t, color);
        int count = 0;
        for (int i = 0; i < 17 * 17; ++i) count += pixels[i] != 0;
        CHECK(count == expected_counts[t - 1]);
    }

    {
        uint32_t pixels[25];
        for (int i = 0; i < 25; ++i) pixels[i] = UINT32_C(0xA5A5A5A5);
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_ring(&surface, 2, 2, 2, 0, color);
        cw_render_draw_ring(&surface, 2, 2, 2, -1, color);
        cw_render_draw_ring(&surface, 2, 2, -1, 1, color);
        for (int i = 0; i < 25; ++i) CHECK(pixels[i] == UINT32_C(0xA5A5A5A5));
    }

    {
        uint32_t pixels[25] = {0};
        CW_Surface surface = {pixels, 5, 5};
        cw_render_draw_ring(&surface, 2, 2, 2, 6, color);
        CHECK(pixel_at(&surface, 2, 2) != 0);
    }

    {
        uint32_t reference_pixels[25 * 25] = {0};
        CW_Surface reference = {reference_pixels, 25, 25};
        cw_render_draw_ring(&reference, 12, 12, 5, 3, color);

        uint32_t clipped_pixels[64] = {0};
        CW_Surface clipped = {clipped_pixels, 8, 8};
        cw_render_draw_ring(&clipped, 0, 0, 5, 3, color);
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                CHECK((clipped_pixels[y * 8 + x] != 0) ==
                    (reference_pixels[(y + 12) * 25 + (x + 12)] != 0));
            }
        }
    }
    return 0;
}

static int test_shape_clipping(void) {
    const CW_Color color = {255, 128, 0, 255};
    uint32_t reference_pixels[81] = {0};
    CW_Surface reference = {reference_pixels, 9, 9};
    cw_render_draw_disk(&reference, 4, 4, 3, color);

    uint32_t clipped_pixels[16] = {0};
    CW_Surface clipped = {clipped_pixels, 4, 4};
    /* The geometric center (0, 0) of the clipped surface corresponds to
       reference coordinate (4, 4). */
    cw_render_draw_disk(&clipped, 0, 0, 3, color);
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            CHECK((clipped_pixels[y * 4 + x] != 0) ==
                (reference_pixels[(y + 4) * 9 + (x + 4)] != 0));
        }
    }
    return 0;
}

int main(void) {
    if (test_clear_and_pixel_format() != 0) return 1;
    if (test_point_clipping() != 0) return 1;
    if (test_alpha_blending() != 0) return 1;
    if (test_line_directions() != 0) return 1;
    if (test_all_grid_lines() != 0) return 1;
    if (test_bars() != 0) return 1;
    if (test_arms() != 0) return 1;
    if (test_cross_composition_and_coordinates() != 0) return 1;
    if (test_midpoint_circle_and_disk() != 0) return 1;
    if (test_midpoint_ring() != 0) return 1;
    if (test_shape_clipping() != 0) return 1;
    return 0;
}
