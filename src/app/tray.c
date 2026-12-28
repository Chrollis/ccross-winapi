#include "tray.h"

#include <shellapi.h>
#include <string.h>
#include <wchar.h>

static const UINT kTrayIconId = 1;

static void tray_copy_tooltip(wchar_t out[128], const wchar_t* tooltip) {
    if (tooltip == NULL) {
        out[0] = L'\0';
        return;
    }
    size_t length = wcslen(tooltip);
    if (length >= 128) length = 127;
    memcpy(out, tooltip, length * sizeof(wchar_t));
    out[length] = L'\0';
}

bool cw_tray_add(CW_Tray* tray) {
    if (tray == NULL || tray->owner == NULL || tray->icon == NULL || tray->callback_message == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    NOTIFYICONDATAW data = {
        .cbSize = sizeof(data),
        .hWnd = tray->owner,
        .uID = tray->id,
        .uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP,
        .uCallbackMessage = tray->callback_message,
        .hIcon = tray->icon,
    };
    wcscpy_s(data.szTip, sizeof(data.szTip) / sizeof(data.szTip[0]), tray->tooltip);

    SetLastError(0);
    if (!Shell_NotifyIconW(NIM_ADD, &data)) {
        const DWORD error = GetLastError();
        tray->added = false;
        SetLastError(error != ERROR_SUCCESS ? error : ERROR_FUNCTION_FAILED);
        return false;
    }
    tray->added = true;

    NOTIFYICONDATAW version = {
        .cbSize = sizeof(version),
        .hWnd = tray->owner,
        .uID = tray->id,
        .uFlags = NIF_MESSAGE,
        .uCallbackMessage = tray->callback_message,
        .uVersion = NOTIFYICON_VERSION_4,
    };
    Shell_NotifyIconW(NIM_SETVERSION, &version);
    return true;
}

void cw_tray_remove(CW_Tray* tray) {
    if (tray == NULL || !tray->added) return;
    NOTIFYICONDATAW data = {
        .cbSize = sizeof(data),
        .hWnd = tray->owner,
        .uID = tray->id,
    };
    Shell_NotifyIconW(NIM_DELETE, &data);
    tray->added = false;
}

bool cw_tray_ctor(CW_Tray* tray, HWND owner, HICON icon, UINT callback_message, const wchar_t* tooltip) {
    if (tray == NULL || owner == NULL || icon == NULL || callback_message == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    CW_Tray created = {
        .owner = owner,
        .icon = icon,
        .id = kTrayIconId,
        .callback_message = callback_message,
    };
    tray_copy_tooltip(created.tooltip, tooltip);
    if (!cw_tray_add(&created)) return false;
    *tray = created;
    return true;
}

void cw_tray_dtor(CW_Tray* tray) {
    if (tray == NULL) return;
    cw_tray_remove(tray);
    *tray = (CW_Tray){0};
}
