#define WIN32_LEAN_AND_MEAN
#include <stdint.h>
#include <windows.h>
#include "overlay.h"

static LPCWSTR kMainClass = L"CCrossMainWindow";
static int kOverlaySize = 64;

enum {
    kMsgUpdateOverlay = WM_APP + 1,
};

static void fill_test_cross(Overlay* overlay) {
    const uint32_t red = UINT32_C(0xFF00FF00);
    for (int y = 0; y < overlay->h; ++y) {
        for (int x = 0; x < overlay->w; ++x) {
            const bool vertical = x >= 31 && x < 33 && y >= 12 && y < 52;
            const bool horizontal = y >= 31 && y < 33 && x >= 12 && x < 52;
            overlay->pixels[y * overlay->w + x] = vertical || horizontal ? red : 0;
        }
    }
}

static void app_show_win32_error(const wchar_t* operation, DWORD error) {
    LPWSTR message = NULL;
    const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    FormatMessageW(flags, NULL, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&message, 0, NULL);
    MessageBoxW(NULL, message != NULL ? message : L"Unknown Win32 error.", operation, MB_OK | MB_ICONERROR);
    LocalFree(message);
}

typedef struct App {
    HINSTANCE instance;
    HWND main_window;
    Overlay overlay;
} App;

static bool app_main_is_foreground(const App* app) {
    if (app->main_window == NULL || app->overlay.window == NULL) return false;
    if (!IsWindow(app->main_window)) return false;
    if (!IsWindowVisible(app->main_window)) return false;
    if (IsIconic(app->main_window)) return false;
    return GetForegroundWindow() == app->main_window;
}

static void app_update_overlay(App* app) {
    if (app == NULL || app->overlay.window == NULL) return;
    if (!app_main_is_foreground(app)) {
        ShowWindow(app->overlay.window, SW_HIDE);
        return;
    }

    RECT client;
    POINT origin = {0, 0};
    if (!GetClientRect(app->main_window, &client) || !ClientToScreen(app->main_window, &origin)) {
        ShowWindow(app->overlay.window, SW_HIDE);
        return;
    }
    if (client.right <= client.left || client.bottom <= client.top) {
        ShowWindow(app->overlay.window, SW_HIDE);
        return;
    }

    app->overlay.x = origin.x + (client.right - client.left - app->overlay.w) / 2;
    app->overlay.y = origin.y + (client.bottom - client.top - app->overlay.h) / 2;

    if (!overlay_present(&app->overlay)) {
        ShowWindow(app->overlay.window, SW_HIDE);
        return;
    }
    if (!SetWindowPos(app->overlay.window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE)) {
        ShowWindow(app->overlay.window, SW_HIDE);
    }
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    App* app = (App*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE: {
            const CREATESTRUCTW* create = (const CREATESTRUCTW*)lParam;
            app = (App*)create->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)app);
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
        case kMsgUpdateOverlay:
            if (app != NULL) app_update_overlay(app);
            return 0;
        case WM_ACTIVATE:
            if (app != NULL && app->overlay.window != NULL) {
                if (LOWORD(wParam) == WA_INACTIVE) {
                    ShowWindow(app->overlay.window, SW_HIDE);
                } else {
                    PostMessageW(hwnd, kMsgUpdateOverlay, 0, 0);
                }
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        case WM_WINDOWPOSCHANGED: {
            const LRESULT result = DefWindowProcW(hwnd, msg, wParam, lParam);
            if (app != NULL && app->overlay.window != NULL) {
                if (app_main_is_foreground(app)) {
                    app_update_overlay(app);
                } else {
                    ShowWindow(app->overlay.window, SW_HIDE);
                }
            }
            return result;
        }
        case WM_SIZE:
            if (app != NULL && app->overlay.window != NULL && wParam == SIZE_MINIMIZED) {
                ShowWindow(app->overlay.window, SW_HIDE);
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        case WM_SHOWWINDOW:
            if (app != NULL && app->overlay.window != NULL && !wParam) {
                ShowWindow(app->overlay.window, SW_HIDE);
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        case WM_DESTROY: {
            if (app != NULL) {
                overlay_dtor(&app->overlay);
                app->main_window = NULL;
            }
            PostQuitMessage(0);
            return 0;
        }
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    (void)hPrevInstance;
    (void)lpCmdLine;

    App app = {
        .instance = hInstance,
    };

    WNDCLASSW window_class = {
        .lpfnWndProc = MainWndProc,
        .hInstance = hInstance,
        .lpszClassName = kMainClass,
        .hCursor = LoadCursorW(NULL, IDC_ARROW),
        .hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(101)),
        .hbrBackground = GetSysColorBrush(COLOR_WINDOW),
    };

    SetLastError(0);
    if (RegisterClassW(&window_class) == 0) {
        app_show_win32_error(L"RegisterClassW", GetLastError());
        return 1;
    }

    SetLastError(0);
    HWND window = CreateWindowExW(
        0, kMainClass, L"CCross", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, NULL,
        NULL, hInstance, &app);
    if (window == NULL) {
        app_show_win32_error(L"CreateWindowExW", GetLastError());
        return 1;
    }

    const int overlay_x = (GetSystemMetrics(SM_CXSCREEN) - kOverlaySize) / 2;
    const int overlay_y = (GetSystemMetrics(SM_CYSCREEN) - kOverlaySize) / 2;

    SetLastError(0);
    if (!overlay_ctor(&app.overlay, hInstance, overlay_x, overlay_y, kOverlaySize, kOverlaySize)) {
        app_show_win32_error(L"overlay_ctor", GetLastError());
        DestroyWindow(window);
        return 1;
    }

    app.main_window = window;
    fill_test_cross(&app.overlay);
    ShowWindow(window, nShowCmd);
    UpdateWindow(window);
    PostMessageW(window, kMsgUpdateOverlay, 0, 0);

    MSG msg;
    BOOL result;
    while ((result = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return result == -1 ? 1 : (int)msg.wParam;
}
