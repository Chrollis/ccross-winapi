#pragma once
#define WIN32_LEAN_AND_MEAN
#include <stdint.h>
#include <windows.h>

/*
 * Overlay owns window, dc, curr, and prev.
 * pixels borrows memory owned by curr and must not be freed.
 * overlay_ctor expects a zero-initialized Overlay.
 * On failure it leaves the Overlay zeroed and preserves GetLastError().
 * overlay_dtor is safe repeatedly, including on a zeroed Overlay.
 */
typedef struct Overlay {
    HWND window;
    HDC dc;
    HBITMAP curr;
    HGDIOBJ prev;
    uint32_t* pixels;
    int x, y, w, h;
} Overlay;

bool overlay_ctor(Overlay* overlay, HINSTANCE hInstance, int x, int y, int w, int h);
bool overlay_present(Overlay* overlay);
void overlay_dtor(Overlay* overlay);
