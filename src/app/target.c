#include "target.h"
#include "cw_exception.h"

static CW_Target* g_target;

static void target_uninstall_object_hook(CW_Target* target) {
    if (target->object_hook != NULL) {
        UnhookWinEvent(target->object_hook);
        target->object_hook = NULL;
    }
}

static void target_notify(const CW_Target* target) {
    if (target->notify_wnd != NULL) {
        PostMessageW(target->notify_wnd, target->notify_msg, 0, 0);
    }
}

static void CALLBACK target_win_event_proc(
    HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG id_object, LONG id_child,
    DWORD event_thread, DWORD event_time) {
    (void)hook;
    (void)event_thread;
    (void)event_time;

    CW_Target* target = g_target;
    if (target == NULL) return;

    if (event == EVENT_SYSTEM_FOREGROUND) {
        target_notify(target);
        return;
    }

    if (id_object != OBJID_WINDOW || id_child != CHILDID_SELF ||
        hwnd != target->window) {
        return;
    }

    if (event == EVENT_OBJECT_DESTROY) {
        target->window = NULL;
    }
    target_notify(target);
}

void cw_target_clear(CW_Target* target) {
    if (target == NULL) return;
    target_uninstall_object_hook(target);
    target->window = NULL;
}

bool cw_target_set(CW_Target* target, HWND window) {
    CW_DEBUG(target != NULL);

    if (window == NULL) {
        cw_target_clear(target);
        return true;
    }
    if (!IsWindow(window)) {
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return false;
    }

    window = GetAncestor(window, GA_ROOT);
    if (window == NULL) {
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return false;
    }
    if (window == target->window) return true;

    DWORD process_id = 0;
    if (GetWindowThreadProcessId(window, &process_id) == 0 || process_id == 0) {
        if (GetLastError() == ERROR_SUCCESS) {
            SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        }
        return false;
    }

    SetLastError(0);
    HWINEVENTHOOK new_hook = SetWinEventHook(
        EVENT_OBJECT_DESTROY, EVENT_OBJECT_LOCATIONCHANGE,
        NULL, target_win_event_proc, process_id, 0, WINEVENT_OUTOFCONTEXT);
    if (new_hook == NULL) {
        if (GetLastError() == ERROR_SUCCESS) {
            SetLastError(ERROR_FUNCTION_FAILED);
        }
        return false;
    }

    target_uninstall_object_hook(target);
    target->object_hook = new_hook;
    target->window = window;
    return true;
}

bool cw_target_ctor(
    CW_Target* target, HWND notify_wnd, UINT notify_msg, HWND initial_window) {
    CW_DEBUG(target != NULL && notify_wnd != NULL);
    if (g_target != NULL) {
        SetLastError(ERROR_ALREADY_EXISTS);
        return false;
    }

    *target = (CW_Target){
        .notify_wnd = notify_wnd,
        .notify_msg = notify_msg,
    };
    g_target = target;

    SetLastError(0);
    target->foreground_hook = SetWinEventHook(
        EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
        NULL, target_win_event_proc, 0, 0, WINEVENT_OUTOFCONTEXT);
    if (target->foreground_hook == NULL) {
        if (GetLastError() == ERROR_SUCCESS) {
            SetLastError(ERROR_FUNCTION_FAILED);
        }
        goto fail;
    }

    if (initial_window != NULL && !cw_target_set(target, initial_window)) {
        goto fail;
    }
    return true;

fail: {
    const DWORD error = GetLastError();
    cw_target_dtor(target);
    SetLastError(error);
    return false;
}
}

void cw_target_dtor(CW_Target* target) {
    if (target == NULL) return;

    if (g_target == target) g_target = NULL;
    target_uninstall_object_hook(target);
    if (target->foreground_hook != NULL) {
        UnhookWinEvent(target->foreground_hook);
        target->foreground_hook = NULL;
    }
    *target = (CW_Target){0};
}

bool cw_target_is_foreground(const CW_Target* target) {
    if (target == NULL || target->window == NULL) return false;
    if (!IsWindow(target->window) || !IsWindowVisible(target->window) ||
        IsIconic(target->window)) {
        return false;
    }
    return GetForegroundWindow() == target->window;
}
