#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "config.h"
#include "overlay.h"
#include "target.h"
#include "tray.h"
#include "webview/webview.h"

#define CW_APP_MAIN_WINDOW_CLASS L"CCrossMainWnd"
#define CW_APP_SINGLE_INSTANCE_MUTEX L"Local\\Chrollis.CCross.SingleInstance"
#define CW_APP_ACTIVATE_MESSAGE (WM_APP + 3)

typedef struct CW_App {
    HINSTANCE instance;
    HICON icon;                // shared resource
    HWND main_wnd;             // owned
    webview_t webview;         // owned
    CW_Overlay overlay;        // owned
    CW_Config config;          // owns crosshair.image.pixels
    CW_Target target;          // owns hooks, borrows target.window
    CW_Tray tray;              // owns notification-area registration
    wchar_t executable_dir[MAX_PATH];
    wchar_t config_dir[MAX_PATH];
    wchar_t config_path[MAX_PATH];
    UINT taskbar_created_msg;
    uint64_t startup_started_ms;
    int show_command;
    bool com_is_init;
    bool exiting;
    bool ui_revealed;
} CW_App;

bool cw_app_init(CW_App* app, HINSTANCE hInstance);
int cw_app_run(CW_App* app, int nShowCmd);
void cw_app_dtor(CW_App* app);
bool cw_app_set_target(CW_App* app, HWND target_wnd);
bool cw_app_apply_config(CW_App* app, const CW_Config* config);
bool cw_app_open_config_folder(const CW_App* app);
void cw_app_reveal_ui(CW_App* app);
