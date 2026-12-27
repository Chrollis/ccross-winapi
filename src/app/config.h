#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "cw_render.h"

/*
 * Image pixels are runtime data and are never serialized. image_path is a
 * null-terminated path; an empty string disables the image. Relative paths
 * are resolved by the app against the executable directory.
 *
 * cw_config_load overwrites *cfg without freeing any previous runtime image;
 * destroy it first when reloading.
 */
typedef struct CW_Config {
    bool cross_enabled;
    CW_Cross crosshair;
    wchar_t image_path[MAX_PATH];
} CW_Config;

void cw_config_defaults(CW_Config* cfg);
bool cw_config_load(LPCWSTR path, CW_Config* cfg);
bool cw_config_save(LPCWSTR path, const CW_Config* cfg);
