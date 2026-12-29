#include "app.h"

#include <objbase.h>
#include <shellapi.h>

#include "bridge.h"
#include "cw_exception.h"
#include "cw_render.h"
#include "image.h"
#include "path.h"
#include "webview_host.h"

static const char kUiDevUrl[] = "http://127.0.0.1:5173/";
static const char kUiHostedUrl[] = "https://ccross.local/index.html";
static const wchar_t kUiHostName[] = L"ccross.local";
static int kInitialOverlaySize = 128;
static const UINT_PTR kStartupTimerId = 1;
static const ULONGLONG kStartupTimeoutMs = 10000;

enum {
    kMsgUpdateOverlay = WM_APP + 1,
    kMsgTray = WM_APP + 2,
};

enum {
    kTrayCommandOpen = 1,
    kTrayCommandExit = 2,
};

static void app_show_win32_error(const wchar_t* operation, DWORD error) {
    LPWSTR message = NULL;
    const DWORD flags =
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    FormatMessageW(
        flags, NULL, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&message, 0, NULL);
    MessageBoxW(
        NULL, message != NULL ? message : L"Unknown Win32 error.", operation,
        MB_OK | MB_ICONERROR);
    LocalFree(message);
}

static void app_load_configured_image(CW_App* app, const wchar_t* executable_dir) {
    CW_Image image = {0};
    if (app->config.image_path[0] != L'\0') {
        wchar_t image_path[MAX_PATH];
        if (cw_path_join(executable_dir, app->config.image_path, image_path)) {
            cw_image_load_wic(image_path, &image);
        }
    }

    cw_image_dtor(&app->config.crosshair.image);
    app->config.crosshair.image = image;
}

static void app_render_crosshair(CW_App* app) {
    CW_Surface surface = {
        .pixels = app->overlay.pixels,
        .w = app->overlay.w,
        .h = app->overlay.h,
    };

    cw_render_clear(&surface);
    if (app->config.cross_enabled) {
        cw_render_draw_cross(&surface, &app->config.crosshair);
    }
}

static void app_resize_webview(CW_App* app) {
    if (app == NULL || app->main_wnd == NULL || app->webview == NULL) return;

    HWND widget = webview_get_native_handle(app->webview, WEBVIEW_NATIVE_HANDLE_KIND_UI_WIDGET);
    RECT client;
    if (widget == NULL || !GetClientRect(app->main_wnd, &client)) return;
    MoveWindow(widget, 0, 0, client.right - client.left, client.bottom - client.top, TRUE);
}

static bool app_load_ui(CW_App* app) {
    wchar_t ui_dir[MAX_PATH];
    wchar_t index_path[MAX_PATH];
    if (cw_path_join(app->executable_dir, L"ui", ui_dir) &&
        cw_path_join(ui_dir, L"index.html", index_path) &&
        GetFileAttributesW(index_path) != INVALID_FILE_ATTRIBUTES) {
        if (!cw_webview_host_folder(app->webview, kUiHostName, ui_dir)) {
            return false;
        }
        return !WEBVIEW_FAILED(webview_navigate(app->webview, kUiHostedUrl));
    }
    return !WEBVIEW_FAILED(webview_navigate(app->webview, kUiDevUrl));
}

static void app_show_main_window(CW_App* app) {
    if (app == NULL || app->main_wnd == NULL) return;
    ShowWindow(app->main_wnd, IsIconic(app->main_wnd) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(app->main_wnd);
}

static void app_request_exit(CW_App* app) {
    if (app == NULL) return;
    app->exiting = true;
    if (app->main_wnd != NULL) KillTimer(app->main_wnd, kStartupTimerId);
    cw_tray_dtor(&app->tray);
    if (app->webview != NULL) {
        webview_destroy(app->webview);
        app->webview = NULL;
    }
    if (app->main_wnd != NULL && IsWindow(app->main_wnd)) {
        DestroyWindow(app->main_wnd);
    }
}

void cw_app_reveal_ui(CW_App* app) {
    if (app == NULL || app->ui_revealed) return;
    app->ui_revealed = true;
    if (app->main_wnd != NULL) KillTimer(app->main_wnd, kStartupTimerId);

    HWND widget =
        app->webview != NULL
            ? webview_get_native_handle(
                  app->webview, WEBVIEW_NATIVE_HANDLE_KIND_UI_WIDGET)
            : NULL;
    if (widget != NULL && app->main_wnd != NULL) {
        RECT client;
        if (GetClientRect(app->main_wnd, &client)) {
            MoveWindow(
                widget, 0, 0, client.right - client.left,
                client.bottom - client.top, TRUE);
        }
        ShowWindow(widget, SW_SHOW);
        UpdateWindow(widget);
    }
    if (app->main_wnd != NULL && IsWindow(app->main_wnd)) {
        const int command = app->show_command != 0 ? app->show_command : SW_SHOWNORMAL;
        ShowWindow(app->main_wnd, command);
        UpdateWindow(app->main_wnd);
    }
}

static void app_handle_tray_command(CW_App* app, UINT command) {
    if (app == NULL) return;
    if (command == kTrayCommandOpen) {
        app_show_main_window(app);
    } else if (command == kTrayCommandExit) {
        app_request_exit(app);
    }
}

static void app_show_tray_menu(CW_App* app) {
    if (app == NULL || app->main_wnd == NULL) return;
    HMENU menu = CreatePopupMenu();
    if (menu == NULL) return;

    AppendMenuW(menu, MF_STRING, kTrayCommandOpen, L"Open CCross");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, kTrayCommandExit, L"Exit");

    POINT cursor;
    GetCursorPos(&cursor);
    SetForegroundWindow(app->main_wnd);
    const UINT command = (UINT)TrackPopupMenu(
        menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
        cursor.x, cursor.y, 0, app->main_wnd, NULL);
    PostMessageW(app->main_wnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (command != 0) app_handle_tray_command(app, command);
}

static void app_hide_overlay(CW_App* app) {
    if (app == NULL || app->overlay.window == NULL) return;
    if (!SetWindowPos(
            app->overlay.window, HWND_NOTOPMOST, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_HIDEWINDOW)) {
        ShowWindow(app->overlay.window, SW_HIDE);
    }
}

static bool app_set_overlay_z_order(CW_App* app, bool target_is_foreground) {
    HWND overlay = app->overlay.window;
    HWND target = app->target.window;
    const UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;

    const bool target_is_topmost =
        (GetWindowLongPtrW(target, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    if (target_is_foreground || target_is_topmost) {
        return SetWindowPos(overlay, HWND_TOPMOST, 0, 0, 0, 0, flags) != FALSE;
    }

    if (!SetWindowPos(overlay, HWND_NOTOPMOST, 0, 0, 0, 0, flags)) {
        return false;
    }

    HWND above = GetWindow(target, GW_HWNDPREV);
    if (above == NULL || above == overlay) return true;
    if ((GetWindowLongPtrW(above, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0) return true;
    return SetWindowPos(overlay, above, 0, 0, 0, 0, flags) != FALSE;
}

static void app_update_overlay(CW_App* app) {
    if (app == NULL || app->overlay.window == NULL) return;

    if (app->target.window != NULL && !IsWindow(app->target.window)) {
        cw_target_clear(&app->target);
    }
    if (app->target.window == NULL) {
        cw_target_clear(&app->target);
        app_hide_overlay(app);
        return;
    }

    if (!app->config.cross_enabled || !IsWindowVisible(app->target.window) ||
        IsIconic(app->target.window)) {
        app_hide_overlay(app);
        return;
    }

    RECT client;
    POINT origin = {0, 0};
    if (!GetClientRect(app->target.window, &client) ||
        !ClientToScreen(app->target.window, &origin)) {
        app_hide_overlay(app);
        return;
    }
    if (client.right <= client.left || client.bottom <= client.top) {
        app_hide_overlay(app);
        return;
    }

    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    if (app->overlay.w != width || app->overlay.h != height) {
        if (!overlay_resize(&app->overlay, width, height)) {
            app_hide_overlay(app);
            return;
        }
        app_render_crosshair(app);
    }

    app->overlay.x = origin.x;
    app->overlay.y = origin.y;

    if (!overlay_present(&app->overlay)) {
        app_hide_overlay(app);
        return;
    }
    if (!app_set_overlay_z_order(app, cw_target_is_foreground(&app->target))) {
        app_hide_overlay(app);
    }
}

static LRESULT CALLBACK app_main_wnd_proc(
    HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    CW_App* app = (CW_App*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    if (app != NULL && app->taskbar_created_msg != 0 &&
        msg == app->taskbar_created_msg) {
        cw_tray_add(&app->tray);
        return 0;
    }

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
        case CW_APP_ACTIVATE_MESSAGE:
            if (app != NULL && app->ui_revealed) app_show_main_window(app);
            return 0;
        case kMsgTray:
            if (app != NULL) {
                const UINT event = LOWORD(lParam);
                if (event == WM_LBUTTONUP || event == WM_LBUTTONDBLCLK ||
                    event == NIN_SELECT || event == NIN_KEYSELECT) {
                    app_show_main_window(app);
                } else if (event == WM_RBUTTONUP || event == WM_CONTEXTMENU) {
                    app_show_tray_menu(app);
                }
            }
            return 0;
        case WM_COMMAND:
            if (app != NULL && HIWORD(wParam) == 0 && lParam == 0) {
                app_handle_tray_command(app, LOWORD(wParam));
                return 0;
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        case WM_SIZE:
            if (app != NULL) app_resize_webview(app);
            return 0;
        case WM_TIMER:
            if (app != NULL && wParam == kStartupTimerId && !app->ui_revealed) {
                if (GetTickCount64() - app->startup_started_ms >=
                    kStartupTimeoutMs) {
                    cw_app_reveal_ui(app);
                }
                return 0;
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        case WM_CLOSE:
            if (app != NULL && !app->exiting) {
                ShowWindow(hwnd, SW_HIDE);
                return 0;
            }
            if (app != NULL) {
                app_request_exit(app);
            } else {
                DestroyWindow(hwnd);
            }
            return 0;
        case WM_QUERYENDSESSION:
            if (app != NULL) app->exiting = true;
            return TRUE;
        case WM_ENDSESSION:
            if (wParam != 0 && app != NULL) app_request_exit(app);
            return 0;
        case WM_DESTROY:
            if (app != NULL) {
                cw_tray_dtor(&app->tray);
                app->main_wnd = NULL;
            }
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

bool cw_app_init(CW_App* app, HINSTANCE hInstance) {
    CW_DEBUG(app != NULL);
    app->instance = hInstance;

    const HRESULT com_result =
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(com_result)) {
        app_show_win32_error(L"CoInitializeEx", (DWORD)com_result);
        return false;
    }
    app->com_is_init = true;

    LPCWSTR operation = L"cw_path_executable_dir";
    if (!cw_path_executable_dir(app->executable_dir)) goto fail;

    operation = L"cw_path_config_file";
    if (!cw_path_config_file(app->config_path)) goto fail;

    operation = L"cw_path_parent";
    if (!cw_path_parent(app->config_path, app->config_dir)) goto fail;

    operation = L"cw_config_load";
    if (!cw_config_load(app->config_path, &app->config)) goto fail;

    operation = L"cw_config_save";
    if (!cw_config_save(app->config_path, &app->config)) goto fail;

    app_load_configured_image(app, app->executable_dir);

    app->icon = LoadIconW(hInstance, MAKEINTRESOURCEW(101));
    if (app->icon == NULL) {
        SetLastError(ERROR_NOT_FOUND);
        return false;
    }

    WNDCLASSW window_class = {
        .lpfnWndProc = app_main_wnd_proc,
        .hInstance = hInstance,
        .lpszClassName = CW_APP_MAIN_WINDOW_CLASS,
        .hCursor = LoadCursorW(NULL, IDC_ARROW),
        .hIcon = app->icon,
        .hbrBackground = GetSysColorBrush(COLOR_3DFACE),
    };

    operation = L"RegisterClassW";
    SetLastError(0);
    if (RegisterClassW(&window_class) == 0 &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        goto fail;
    }

    operation = L"CreateWindowExW";
    SetLastError(0);
    app->main_wnd = CreateWindowExW(
        0, CW_APP_MAIN_WINDOW_CLASS, L"CCross", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        NULL, NULL, hInstance, app);
    if (app->main_wnd == NULL) goto fail;

    operation = L"RegisterWindowMessageW";
    SetLastError(0);
    app->taskbar_created_msg = RegisterWindowMessageW(L"TaskbarCreated");
    if (app->taskbar_created_msg == 0) goto fail;

    operation = L"cw_tray_ctor";
    SetLastError(0);
    if (!cw_tray_ctor(
            &app->tray, app->main_wnd, app->icon, kMsgTray, L"CCross")) {
        goto fail;
    }

    operation = L"webview_create";
    SetLastError(0);
#ifdef CW_NDEBUG
    app->webview = webview_create(0, app->main_wnd);
#else
    app->webview = webview_create(1, app->main_wnd);
#endif
    if (app->webview == NULL) {
        SetLastError(ERROR_NOT_SUPPORTED);
        goto fail;
    }
    HWND webview_widget =
        webview_get_native_handle(
            app->webview, WEBVIEW_NATIVE_HANDLE_KIND_UI_WIDGET);
    if (webview_widget != NULL) ShowWindow(webview_widget, SW_HIDE);

    operation = L"webview_set_size";
    if (WEBVIEW_FAILED(webview_set_size(app->webview, 1180, 780, WEBVIEW_HINT_NONE))) {
        SetLastError(ERROR_GEN_FAILURE);
        goto fail;
    }
    cw_webview_set_default_background(app->webview, 255, 243, 243, 243);
    app_resize_webview(app);

    const int overlay_x = (GetSystemMetrics(SM_CXSCREEN) - kInitialOverlaySize) / 2;
    const int overlay_y = (GetSystemMetrics(SM_CYSCREEN) - kInitialOverlaySize) / 2;

    operation = L"overlay_ctor";
    SetLastError(0);
    if (!overlay_ctor(
            &app->overlay, hInstance, overlay_x, overlay_y,
            kInitialOverlaySize, kInitialOverlaySize)) {
        goto fail;
    }

    app_render_crosshair(app);

    operation = L"cw_target_ctor";
    SetLastError(0);
    if (!cw_target_ctor(
            &app->target, app->main_wnd, kMsgUpdateOverlay, NULL)) {
        goto fail;
    }

    operation = L"cw_bridge_init";
    SetLastError(0);
    if (!cw_bridge_init(app)) goto fail;

    operation = L"ui_load";
    if (!app_load_ui(app)) {
        SetLastError(ERROR_GEN_FAILURE);
        goto fail;
    }

    return true;

fail: {
    const DWORD error = GetLastError();
    app_show_win32_error(operation, error);
    cw_app_dtor(app);
    SetLastError(error);
    return false;
}
}

int cw_app_run(CW_App* app, int nShowCmd) {
    CW_DEBUG(app != NULL);
    if (app == NULL || app->main_wnd == NULL) return 1;

    app->show_command = nShowCmd;
    app->startup_started_ms = GetTickCount64();
    if (!app->ui_revealed) {
        SetTimer(app->main_wnd, kStartupTimerId, 100, NULL);
    } else {
        ShowWindow(app->main_wnd, nShowCmd);
        UpdateWindow(app->main_wnd);
    }
    PostMessageW(app->main_wnd, kMsgUpdateOverlay, 0, 0);

    MSG msg;
    BOOL result;
    while ((result = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return result == -1 ? 1 : (int)msg.wParam;
}

void cw_app_dtor(CW_App* app) {
    if (app == NULL) return;

    cw_target_dtor(&app->target);
    overlay_dtor(&app->overlay);
    cw_tray_dtor(&app->tray);
    if (app->main_wnd != NULL) KillTimer(app->main_wnd, kStartupTimerId);

    if (app->webview != NULL) {
        webview_destroy(app->webview);
        app->webview = NULL;
    }
    if (app->main_wnd != NULL && IsWindow(app->main_wnd)) {
        DestroyWindow(app->main_wnd);
    }
    app->main_wnd = NULL;

    cw_image_dtor(&app->config.crosshair.image);

    if (app->com_is_init) {
        CoUninitialize();
        app->com_is_init = false;
    }

    *app = (CW_App){0};
}

bool cw_app_set_target(CW_App* app, HWND target_wnd) {
    CW_DEBUG(app != NULL);

    if (target_wnd != NULL) {
        if (!IsWindow(target_wnd)) {
            SetLastError(ERROR_INVALID_WINDOW_HANDLE);
            return false;
        }
        target_wnd = GetAncestor(target_wnd, GA_ROOT);
        if (target_wnd == NULL || target_wnd == app->overlay.window ||
            target_wnd == app->main_wnd) {
            SetLastError(ERROR_INVALID_WINDOW_HANDLE);
            return false;
        }
    }

    if (!cw_target_set(&app->target, target_wnd)) return false;
    app_update_overlay(app);
    return true;
}

bool cw_app_apply_config(CW_App* app, const CW_Config* config) {
    if (app == NULL || config == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    CW_Config next = *config;
    next.crosshair.image = (CW_Image){0};
    if (!cw_config_save(app->config_path, &next)) return false;

    cw_image_dtor(&app->config.crosshair.image);
    app->config = next;
    app_load_configured_image(app, app->executable_dir);
    app_render_crosshair(app);
    app_update_overlay(app);
    return true;
}

bool cw_app_open_config_folder(const CW_App* app) {
    if (app == NULL || app->config_dir[0] == L'\0') {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    const HINSTANCE result =
        ShellExecuteW(NULL, L"open", app->config_dir, NULL, NULL, SW_SHOWNORMAL);
    if ((INT_PTR)result <= 32) {
        SetLastError((DWORD)(INT_PTR)result);
        return false;
    }
    return true;
}
