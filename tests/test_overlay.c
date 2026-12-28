#include "overlay.h"

#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

int main(void) {
    CW_Overlay overlay = {0};
    CHECK(overlay_ctor(&overlay, GetModuleHandleW(NULL), 0, 0, 4, 3));
    CHECK(overlay.w == 4 && overlay.h == 3);
    CHECK(overlay.pixels != NULL);

    uint32_t* initial_pixels = overlay.pixels;
    overlay.pixels[0] = UINT32_C(0xAABBCCDD);
    CHECK(overlay_resize(&overlay, 4, 3));
    CHECK(overlay.pixels == initial_pixels);
    CHECK(overlay.pixels[0] == UINT32_C(0xAABBCCDD));

    CHECK(overlay_resize(&overlay, 7, 5));
    CHECK(overlay.w == 7 && overlay.h == 5);
    CHECK(overlay.pixels != NULL);

    uint32_t* resized_pixels = overlay.pixels;
    CHECK(!overlay_resize(&overlay, 0, 5));
    CHECK(overlay.w == 7 && overlay.h == 5);
    CHECK(overlay.pixels == resized_pixels);
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER);

    overlay_dtor(&overlay);
    CHECK(overlay.window == NULL && overlay.dc == NULL);
    CHECK(overlay.curr == NULL && overlay.pixels == NULL);
    CHECK(!overlay_resize(&overlay, 4, 4));
    CHECK(GetLastError() == ERROR_INVALID_STATE);
    return 0;
}
