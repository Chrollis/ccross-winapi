#include "config.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static int color_equal(CW_Color left, CW_Color right) {
    return left.r == right.r && left.g == right.g && left.b == right.b && left.a == right.a;
}

static int ring_equal(const CW_Ring* left, const CW_Ring* right) {
    return left->enabled == right->enabled && left->radius == right->radius &&
           left->thickness == right->thickness && color_equal(left->color, right->color);
}

static int arms_equal(const CW_Arm* left, const CW_Arm* right) {
    return left->enabled == right->enabled && left->right == right->right && left->up == right->up &&
           left->left == right->left && left->down == right->down && left->gap == right->gap &&
           left->length == right->length && left->thickness == right->thickness &&
           color_equal(left->color, right->color);
}

int main(void) {
    CW_Config defaults;
    cw_config_defaults(&defaults);
    CHECK(defaults.cross_enabled);
    CHECK(defaults.image_path[0] == L'\0');
    CHECK(defaults.crosshair.image.pixels == NULL);
    CHECK(defaults.crosshair.cross_x == 0 && defaults.crosshair.cross_y == 0);
    CHECK(defaults.crosshair.image_x == 0 && defaults.crosshair.image_y == 0);
    CHECK(defaults.crosshair.image_scale_x == 100);
    CHECK(defaults.crosshair.image_scale_y == 100);

    wchar_t temp_dir[MAX_PATH];
    const DWORD temp_dir_length = GetTempPathW((DWORD)(sizeof(temp_dir) / sizeof(temp_dir[0])), temp_dir);
    CHECK(temp_dir_length > 0 && temp_dir_length < sizeof(temp_dir) / sizeof(temp_dir[0]));

    wchar_t path[MAX_PATH];
    CHECK(GetTempFileNameW(temp_dir, L"ccr", 0, path) != 0);

    CW_Config expected = defaults;
    expected.cross_enabled = false;
    expected.crosshair.cross_x = -7;
    expected.crosshair.cross_y = 11;
    expected.crosshair.angle_deg = 30;
    expected.crosshair.image_x = 3;
    expected.crosshair.image_y = 5;
    expected.crosshair.image_scale_x = 125;
    expected.crosshair.image_scale_y = 75;
    expected.crosshair.inner_ring.enabled = false;
    expected.crosshair.inner_ring.radius = 4;
    expected.crosshair.inner_ring.thickness = 3;
    expected.crosshair.inner_ring.color = (CW_Color){1, 2, 3, 4};
    expected.crosshair.arms.up = false;
    expected.crosshair.arms.gap = 9;
    expected.crosshair.arms.length = 27;
    expected.crosshair.arms.thickness = 5;
    expected.crosshair.arms.color = (CW_Color){255, 128, 64, 32};
    expected.crosshair.outer_ring.radius = 31;
    static const wchar_t image_path[] = L"assets\\icon.png";
    memcpy(expected.image_path, image_path, sizeof(image_path));

    CHECK(cw_config_save(path, &expected));

    wchar_t temp_path[MAX_PATH + 8];
    swprintf(temp_path, sizeof(temp_path) / sizeof(temp_path[0]), L"%ls.tmp", path);
    CHECK(GetFileAttributesW(temp_path) == INVALID_FILE_ATTRIBUTES);

    CW_Config loaded = {0};
    CHECK(cw_config_load(path, &loaded));
    CHECK(loaded.cross_enabled == expected.cross_enabled);
    CHECK(loaded.crosshair.cross_x == expected.crosshair.cross_x);
    CHECK(loaded.crosshair.cross_y == expected.crosshair.cross_y);
    CHECK(loaded.crosshair.angle_deg == expected.crosshair.angle_deg);
    CHECK(loaded.crosshair.image_x == expected.crosshair.image_x);
    CHECK(loaded.crosshair.image_y == expected.crosshair.image_y);
    CHECK(loaded.crosshair.image_scale_x == expected.crosshair.image_scale_x);
    CHECK(loaded.crosshair.image_scale_y == expected.crosshair.image_scale_y);
    CHECK(ring_equal(&loaded.crosshair.inner_ring, &expected.crosshair.inner_ring));
    CHECK(arms_equal(&loaded.crosshair.arms, &expected.crosshair.arms));
    CHECK(ring_equal(&loaded.crosshair.outer_ring, &expected.crosshair.outer_ring));
    CHECK(wcscmp(loaded.image_path, expected.image_path) == 0);
    CHECK(loaded.crosshair.image.pixels == NULL);

    CHECK(DeleteFileW(path));

    CW_Config missing = {0};
    CHECK(cw_config_load(path, &missing));
    CHECK(missing.cross_enabled == defaults.cross_enabled);
    CHECK(ring_equal(&missing.crosshair.inner_ring, &defaults.crosshair.inner_ring));
    CHECK(arms_equal(&missing.crosshair.arms, &defaults.crosshair.arms));
    CHECK(ring_equal(&missing.crosshair.outer_ring, &defaults.crosshair.outer_ring));
    CHECK(missing.image_path[0] == L'\0');
    CHECK(missing.crosshair.image.pixels == NULL);
    CHECK(missing.crosshair.image_scale_x == 100);
    CHECK(missing.crosshair.image_scale_y == 100);
    return 0;
}
