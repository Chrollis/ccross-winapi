#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <stdint.h>
#include "cw_render.h"

/*
 * Decodes the first frame as premultiplied 0xAARRGGBB. Requires COM to be
 * initialized on the calling thread. On success the caller owns out->pixels;
 * on failure *out is reset to an empty image. Destroy any previous image in
 * *out before calling this function.
 */
bool cw_image_load_wic(LPCWSTR path, CW_Image* out);
void cw_image_destroy(CW_Image* img);
