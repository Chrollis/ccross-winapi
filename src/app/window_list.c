#include "window_list.h"

#include <dwmapi.h>
#include <string.h>
#include <wchar.h>

VECTOR_IMPLEMENT(CW_WindowInfo, CW_WindowVector, cw_window_vector)

typedef struct WindowEnumContext {
    CW_WindowVector* windows;
    HWND exclude_a;
    HWND exclude_b;
    bool failed;
} WindowEnumContext;

static const wchar_t* path_basename(const wchar_t* path) {
    const wchar_t* result = path;
    for (const wchar_t* cursor = path; *cursor != L'\0'; ++cursor) {
        if (*cursor == L'\\' || *cursor == L'/') result = cursor + 1;
    }
    return result;
}

static bool window_info_read(HWND hwnd, CW_WindowInfo* info) {
    *info = (CW_WindowInfo){.hwnd = hwnd};

    RECT client;
    if (!GetClientRect(hwnd, &client)) return false;
    info->width = client.right - client.left;
    info->height = client.bottom - client.top;
    if (info->width <= 0 || info->height <= 0) return false;

    DWORD process_id = 0;
    if (GetWindowThreadProcessId(hwnd, &process_id) == 0 || process_id == 0) return false;
    info->process_id = process_id;

    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process_id);
    if (process != NULL) {
        wchar_t image_path[MAX_PATH];
        DWORD image_length = (DWORD)(sizeof(image_path) / sizeof(image_path[0]));
        if (QueryFullProcessImageNameW(process, 0, image_path, &image_length)) {
            image_path[image_length] = L'\0';
            const wchar_t* name = path_basename(image_path);
            const size_t capacity = sizeof(info->process) / sizeof(info->process[0]) - 1;
            size_t length = wcslen(name);
            if (length > capacity) length = capacity;
            memcpy(info->process, name, length * sizeof(wchar_t));
            info->process[length] = L'\0';
        }
        CloseHandle(process);
    }
    if (info->process[0] == L'\0') {
        swprintf(info->process, sizeof(info->process) / sizeof(info->process[0]), L"PID %lu", process_id);
    }

    const int title_length = GetWindowTextLengthW(hwnd);
    if (title_length <= 0) return false;
    GetWindowTextW(hwnd, info->title, (int)(sizeof(info->title) / sizeof(info->title[0])));
    return info->title[0] != L'\0';
}

static BOOL CALLBACK window_list_enum_proc(HWND hwnd, LPARAM l_param) {
    WindowEnumContext* context = (WindowEnumContext*)l_param;
    if (hwnd == context->exclude_a || hwnd == context->exclude_b || !IsWindowVisible(hwnd) ||
        GetWindowTextLengthW(hwnd) <= 0 || (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) != 0) {
        return TRUE;
    }

    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
        return TRUE;
    }

    CW_WindowInfo info;
    if (!window_info_read(hwnd, &info)) return TRUE;
    if (cw_window_vector_push_back(context->windows, &info) != CW_OK) {
        context->failed = true;
        return FALSE;
    }
    return TRUE;
}

bool cw_window_list_refresh(CW_WindowVector* windows, HWND exclude_a, HWND exclude_b) {
    if (windows == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    CW_WindowVector next = cw_window_vector_ctor();
    WindowEnumContext context = {
        .windows = &next,
        .exclude_a = exclude_a,
        .exclude_b = exclude_b,
    };
    if (!EnumWindows(window_list_enum_proc, (LPARAM)&context)) {
        const DWORD error = context.failed ? ERROR_NOT_ENOUGH_MEMORY : GetLastError();
        cw_window_vector_dtor(&next);
        SetLastError(error != ERROR_SUCCESS ? error : ERROR_GEN_FAILURE);
        return false;
    }

    cw_window_vector_dtor(windows);
    *windows = next;
    return true;
}
