#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <stdint.h>

/*
 * CW_Overlay owns window, dc, curr, and prev.
 * pixels borrows memory owned by curr and must not be freed.
 * overlay_ctor expects a zero-initialized CW_Overlay.
 * On failure it leaves the CW_Overlay zeroed and preserves GetLastError().
 * overlay_resize replaces curr and pixels only when dimensions change;
 * on failure the previous buffer remains valid.
 * overlay_dtor is safe repeatedly, including on a zeroed CW_Overlay.
 */
typedef struct CW_Overlay {
    HWND window;
    HDC dc;
    HBITMAP curr;
    HGDIOBJ prev;
    uint32_t* pixels;
    int x, y, w, h;
} CW_Overlay;

bool overlay_ctor(CW_Overlay* overlay, HINSTANCE hInstance, int x, int y, int w, int h);
bool overlay_resize(CW_Overlay* overlay, int w, int h);
bool overlay_present(CW_Overlay* overlay);
void overlay_dtor(CW_Overlay* overlay);
