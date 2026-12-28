#include "overlay.h"

static LPCWSTR kOverlayClass = L"CCrossOverlayWindow";

static LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void overlay_dtor(CW_Overlay* overlay) {
    if (overlay->window != NULL) {
        DestroyWindow(overlay->window);
        overlay->window = NULL;
    }
    if (overlay->dc != NULL) {
        if (overlay->prev != NULL) {
            SelectObject(overlay->dc, overlay->prev);
        }
        DeleteDC(overlay->dc);
        overlay->dc = NULL;
        overlay->prev = NULL;
    }
    if (overlay->curr != NULL) {
        DeleteObject(overlay->curr);
        overlay->curr = NULL;
    }
    overlay->pixels = NULL;
    overlay->x = 0;
    overlay->y = 0;
    overlay->w = 0;
    overlay->h = 0;
}

static bool overlay_ctor_failed(CW_Overlay* overlay) {
    const DWORD error = GetLastError();
    overlay_dtor(overlay);
    SetLastError(error);
    return false;
}

bool overlay_ctor(CW_Overlay* overlay, HINSTANCE hInstance, int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return overlay_ctor_failed(overlay);
    }

    WNDCLASSW window_class = {
        .lpfnWndProc = OverlayWndProc,
        .hInstance = hInstance,
        .lpszClassName = kOverlayClass,
    };
    if (RegisterClassW(&window_class) == 0) {
        if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return overlay_ctor_failed(overlay);
        }
    }

    overlay->window = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, kOverlayClass, L"", WS_POPUP, x, y, w, h, NULL, NULL,
        hInstance, NULL);
    if (overlay->window == NULL) return overlay_ctor_failed(overlay);

    HDC screen_dc = GetDC(NULL);
    if (screen_dc == NULL) return overlay_ctor_failed(overlay);

    overlay->dc = CreateCompatibleDC(screen_dc);
    if (overlay->dc == NULL) {
        const DWORD error = GetLastError();
        ReleaseDC(NULL, screen_dc);
        SetLastError(error);
        return overlay_ctor_failed(overlay);
    }

    BITMAPINFO info = {
        .bmiHeader =
            {
                .biSize = sizeof(info.bmiHeader),
                .biWidth = w,
                .biHeight = -h,
                .biPlanes = 1,
                .biBitCount = 32,
                .biCompression = BI_RGB,
            },
    };

    void* pixels = NULL;
    overlay->curr = CreateDIBSection(screen_dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    ReleaseDC(NULL, screen_dc);
    if (overlay->curr == NULL || pixels == NULL) {
        return overlay_ctor_failed(overlay);
    }
    overlay->pixels = (uint32_t*)pixels;

    HGDIOBJ prev = SelectObject(overlay->dc, overlay->curr);
    if (prev == NULL || prev == HGDI_ERROR) {
        return overlay_ctor_failed(overlay);
    }
    overlay->prev = prev;

    overlay->x = x;
    overlay->y = y;
    overlay->w = w;
    overlay->h = h;
    return true;
}

bool overlay_resize(CW_Overlay* overlay, int w, int h) {
    if (overlay == NULL || overlay->dc == NULL || overlay->curr == NULL) {
        SetLastError(ERROR_INVALID_STATE);
        return false;
    }
    if (w <= 0 || h <= 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    if (overlay->w == w && overlay->h == h) return true;

    const uint64_t stride = (uint64_t)(unsigned)w * sizeof(uint32_t);
    if (stride > SIZE_MAX || (uint64_t)(unsigned)h > SIZE_MAX / stride) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    HDC screen_dc = GetDC(NULL);
    if (screen_dc == NULL) return false;

    BITMAPINFO info = {
        .bmiHeader =
            {
                .biSize = sizeof(info.bmiHeader),
                .biWidth = w,
                .biHeight = -h,
                .biPlanes = 1,
                .biBitCount = 32,
                .biCompression = BI_RGB,
            },
    };

    void* pixels = NULL;
    SetLastError(0);
    HBITMAP bitmap = CreateDIBSection(screen_dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    DWORD error = GetLastError();
    ReleaseDC(NULL, screen_dc);
    if (bitmap == NULL || pixels == NULL) {
        if (bitmap != NULL) DeleteObject(bitmap);
        SetLastError(error != ERROR_SUCCESS ? error : ERROR_NOT_ENOUGH_MEMORY);
        return false;
    }

    HGDIOBJ previous = SelectObject(overlay->dc, bitmap);
    if (previous == NULL || previous == HGDI_ERROR) {
        error = GetLastError();
        DeleteObject(bitmap);
        SetLastError(error != ERROR_SUCCESS ? error : ERROR_INVALID_FUNCTION);
        return false;
    }

    HBITMAP old_bitmap = overlay->curr;
    overlay->curr = bitmap;
    overlay->pixels = (uint32_t*)pixels;
    overlay->w = w;
    overlay->h = h;
    DeleteObject(old_bitmap);
    return true;
}

bool overlay_present(CW_Overlay* overlay) {
    if (overlay->window == NULL || overlay->dc == NULL) {
        SetLastError(ERROR_INVALID_STATE);
        return false;
    }

    HDC screen_dc = GetDC(NULL);
    if (screen_dc == NULL) return false;

    POINT dst = {overlay->x, overlay->y};
    POINT src = {0, 0};
    SIZE size = {overlay->w, overlay->h};
    BLENDFUNCTION blend = {
        .BlendOp = AC_SRC_OVER,
        .BlendFlags = 0,
        .SourceConstantAlpha = 255,
        .AlphaFormat = AC_SRC_ALPHA,
    };

    const BOOL result =
        UpdateLayeredWindow(overlay->window, screen_dc, &dst, &size, overlay->dc, &src, 0, &blend, ULW_ALPHA);
    const DWORD error = GetLastError();
    ReleaseDC(NULL, screen_dc);

    if (!result) {
        SetLastError(error);
        return false;
    }
    ShowWindow(overlay->window, SW_SHOWNOACTIVATE);
    return true;
}
