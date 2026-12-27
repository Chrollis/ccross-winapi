#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <objbase.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include "config.h"
#include "cw_render.h"
#include "image.h"
#include "overlay.h"

static LPCWSTR kMainClass = L"CCrossMainWindow";
static int kOverlaySize = 128;

enum {
    kMsgUpdateOverlay = WM_APP + 1,
};

static void render_crosshair(CW_Overlay* overlay, const CW_Config* config) {
    CW_Surface surface = {
        .pixels = overlay->pixels,
        .w = overlay->w,
        .h = overlay->h,
    };

    cw_render_clear(&surface);
    if (config->cross_enabled) {
        cw_render_draw_cross(&surface, &config->crosshair);
    }
}

static void app_show_win32_error(const wchar_t* operation, DWORD error) {
    LPWSTR message = NULL;
    const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    FormatMessageW(flags, NULL, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&message, 0, NULL);
    MessageBoxW(NULL, message != NULL ? message : L"Unknown Win32 error.", operation, MB_OK | MB_ICONERROR);
    LocalFree(message);
}

static bool app_executable_dir(wchar_t out[MAX_PATH]) {
    wchar_t module_path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(NULL, module_path, MAX_PATH);
    if (length == 0) return false;
    if (length == MAX_PATH) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return false;
    }

    size_t dir_length = length;
    while (dir_length > 0 && module_path[dir_length - 1] != L'\\' && module_path[dir_length - 1] != L'/') {
        --dir_length;
    }
    if (dir_length == 0) {
        SetLastError(ERROR_BAD_PATHNAME);
        return false;
    }

    memcpy(out, module_path, dir_length * sizeof(wchar_t));
    out[dir_length] = L'\0';
    return true;
}

static bool app_path_is_absolute(const wchar_t* path) {
    if (path[0] == L'\\' && path[1] == L'\\') return true;
    const bool drive_letter =
        (path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z');
    return drive_letter && path[1] == L':' && (path[2] == L'\\' || path[2] == L'/');
}

static bool app_join_path(const wchar_t* base, const wchar_t* path, wchar_t out[MAX_PATH]) {
    if (path == NULL || path[0] == L'\0') {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const size_t path_length = wcslen(path);
    if (app_path_is_absolute(path)) {
        if (path_length >= MAX_PATH) {
            SetLastError(ERROR_FILENAME_EXCED_RANGE);
            return false;
        }
        memcpy(out, path, (path_length + 1) * sizeof(wchar_t));
        return true;
    }

    const size_t base_length = wcslen(base);
    const bool needs_separator =
        base_length > 0 && base[base_length - 1] != L'\\' && base[base_length - 1] != L'/';
    const size_t total_length = base_length + (needs_separator ? 1u : 0u) + path_length;
    if (total_length >= MAX_PATH) {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return false;
    }

    memcpy(out, base, base_length * sizeof(wchar_t));
    size_t offset = base_length;
    if (needs_separator) out[offset++] = L'\\';
    memcpy(out + offset, path, (path_length + 1) * sizeof(wchar_t));
    return true;
}

typedef struct CW_App {
    HINSTANCE instance;
    HWND main_window;
    CW_Overlay overlay;
    CW_Config config;
    wchar_t config_path[MAX_PATH];
} CW_App;

static bool app_main_is_foreground(const CW_App* app) {
    if (app->main_window == NULL || app->overlay.window == NULL) return false;
    if (!IsWindow(app->main_window)) return false;
    if (!IsWindowVisible(app->main_window)) return false;
    if (IsIconic(app->main_window)) return false;
    return GetForegroundWindow() == app->main_window;
}

static void app_update_overlay(CW_App* app) {
    if (app == NULL || app->overlay.window == NULL) return;
    if (!app->config.cross_enabled || !app_main_is_foreground(app)) {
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

static void app_load_configured_image(CW_App* app, const wchar_t* executable_dir) {
    CW_Image image = {0};
    if (app->config.image_path[0] != L'\0') {
        wchar_t image_path[MAX_PATH];
        if (app_join_path(executable_dir, app->config.image_path, image_path)) {
            cw_image_load_wic(image_path, &image);
        }
    }

    cw_image_destroy(&app->config.crosshair.image);
    app->config.crosshair.image = image;
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    CW_App* app = (CW_App*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE: {
            const CREATESTRUCTW* create = (const CREATESTRUCTW*)lParam;
            app = (CW_App*)create->lpCreateParams;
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

    CW_App app = {
        .instance = hInstance,
    };
    bool com_initialized = false;
    int exit_code = 1;

    const HRESULT com_result = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(com_result)) {
        app_show_win32_error(L"CoInitializeEx", (DWORD)com_result);
        return 1;
    }
    com_initialized = true;

    wchar_t executable_dir[MAX_PATH];
    if (!app_executable_dir(executable_dir)) {
        app_show_win32_error(L"GetModuleFileNameW", GetLastError());
        goto cleanup;
    }
    if (!app_join_path(executable_dir, L"ccross.ini", app.config_path)) {
        app_show_win32_error(L"config path", GetLastError());
        goto cleanup;
    }
    if (!cw_config_load(app.config_path, &app.config)) {
        app_show_win32_error(L"cw_config_load", GetLastError());
        goto cleanup;
    }
    if (!cw_config_save(app.config_path, &app.config)) {
        app_show_win32_error(L"cw_config_save", GetLastError());
        goto cleanup;
    }
    app_load_configured_image(&app, executable_dir);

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
        goto cleanup;
    }

    SetLastError(0);
    HWND window = CreateWindowExW(
        0, kMainClass, L"CCross", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, NULL,
        NULL, hInstance, &app);
    if (window == NULL) {
        app_show_win32_error(L"CreateWindowExW", GetLastError());
        goto cleanup;
    }
    app.main_window = window;

    const int overlay_x = (GetSystemMetrics(SM_CXSCREEN) - kOverlaySize) / 2;
    const int overlay_y = (GetSystemMetrics(SM_CYSCREEN) - kOverlaySize) / 2;

    SetLastError(0);
    if (!overlay_ctor(&app.overlay, hInstance, overlay_x, overlay_y, kOverlaySize, kOverlaySize)) {
        app_show_win32_error(L"overlay_ctor", GetLastError());
        goto cleanup;
    }

    render_crosshair(&app.overlay, &app.config);
    ShowWindow(window, nShowCmd);
    UpdateWindow(window);
    PostMessageW(window, kMsgUpdateOverlay, 0, 0);

    MSG msg;
    BOOL result;
    while ((result = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    exit_code = result == -1 ? 1 : (int)msg.wParam;

cleanup:
    if (app.main_window != NULL && IsWindow(app.main_window)) {
        DestroyWindow(app.main_window);
    }
    overlay_dtor(&app.overlay);
    cw_image_destroy(&app.config.crosshair.image);
    if (com_initialized) CoUninitialize();
    return exit_code;
}
