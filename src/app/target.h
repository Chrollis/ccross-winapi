#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

/*
 * CW_Target owns both WinEvent hooks and borrows window and notify_wnd.
 * Only one CW_Target may be active per process because WINEVENTPROC has no
 * context parameter.
 */
typedef struct CW_Target {
    HWND window;
    HWND notify_wnd;
    UINT notify_msg;
    HWINEVENTHOOK foreground_hook;
    HWINEVENTHOOK object_hook;
} CW_Target;

bool cw_target_ctor(CW_Target* target, HWND notify_wnd, UINT notify_msg, HWND initial_window);
void cw_target_dtor(CW_Target* target);
bool cw_target_set(CW_Target* target, HWND window);
void cw_target_clear(CW_Target* target);
bool cw_target_is_foreground(const CW_Target* target);
