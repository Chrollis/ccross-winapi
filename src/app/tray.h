#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

/*
 * CW_Tray owns one notification-area registration.
 * icon is borrowed and must stay valid while the tray icon is registered.
 */
typedef struct CW_Tray {
    HWND owner;
    HICON icon;
    UINT id;
    UINT callback_message;
    wchar_t tooltip[128];
    bool added;
} CW_Tray;

bool cw_tray_ctor(CW_Tray* tray, HWND owner, HICON icon, UINT callback_message, const wchar_t* tooltip);
bool cw_tray_add(CW_Tray* tray);
void cw_tray_remove(CW_Tray* tray);
void cw_tray_dtor(CW_Tray* tray);
