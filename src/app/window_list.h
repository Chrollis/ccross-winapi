#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "cw_vector.h"

typedef struct CW_WindowInfo {
    HWND hwnd;
    DWORD process_id;
    wchar_t title[256];
    wchar_t process[MAX_PATH];
    int width;
    int height;
} CW_WindowInfo;

VECTOR_DECLARE(CW_WindowInfo, CW_WindowVector, cw_window_vector)

/*
 * Replaces windows with visible, titled top-level windows in Z order.
 * exclude_a and exclude_b are skipped, typically the app's main and overlay
 * windows. On failure the previous vector contents remain unchanged.
 */
bool cw_window_list_refresh(CW_WindowVector* windows, HWND exclude_a, HWND exclude_b);
