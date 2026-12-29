#include "instance.h"

static bool instance_signal_primary(const wchar_t* window_class, UINT activate_message) {
    for (int attempt = 0; attempt < 40; ++attempt) {
        HWND window = FindWindowW(window_class, NULL);
        if (window != NULL) {
            DWORD process_id = 0;
            GetWindowThreadProcessId(window, &process_id);
            if (process_id != 0) AllowSetForegroundWindow(process_id);
            if (PostMessageW(window, activate_message, 0, 0)) return true;
        }
        Sleep(25);
    }
    return false;
}

CW_InstanceResult cw_instance_acquire(
    CW_Instance* instance, const wchar_t* mutex_name, const wchar_t* window_class, UINT activate_message) {
    if (instance == NULL || mutex_name == NULL || window_class == NULL || activate_message == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return CW_INSTANCE_ERROR;
    }
    *instance = (CW_Instance){0};

    SetLastError(0);
    HANDLE mutex = CreateMutexW(NULL, FALSE, mutex_name);
    if (mutex == NULL) return CW_INSTANCE_ERROR;

    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(mutex);
        instance_signal_primary(window_class, activate_message);
        return CW_INSTANCE_SECONDARY;
    }

    instance->mutex = mutex;
    return CW_INSTANCE_PRIMARY;
}

void cw_instance_dtor(CW_Instance* instance) {
    if (instance == NULL) return;
    if (instance->mutex != NULL) {
        CloseHandle(instance->mutex);
        instance->mutex = NULL;
    }
}
