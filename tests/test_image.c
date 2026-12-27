#include "image.h"

#include <objbase.h>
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
    const HRESULT com_result = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    CHECK(SUCCEEDED(com_result));

    CW_Image image = {0};
    const bool loaded = cw_image_load_wic(CCROSS_TEST_ICON_PNG, &image);
    CHECK(loaded);
    CHECK(image.w == 64 && image.h == 64);
    CHECK(image.pixels != NULL);
    CHECK(image.pixels[0] == 0);
    CHECK((image.pixels[32 * image.w + 32] >> 24) != 0);

    cw_image_destroy(&image);
    CHECK(image.pixels == NULL && image.w == 0 && image.h == 0);
    CoUninitialize();
    return 0;
}
