#include "instance.h"

#include <stdio.h>
#include <wchar.h>

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

static const UINT kTestActivateMessage = WM_APP + 77;

static LRESULT CALLBACK test_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int main(void) {
    wchar_t class_name[64];
    wchar_t mutex_name[64];
    swprintf(class_name, sizeof(class_name) / sizeof(class_name[0]), L"CCrossInstanceTest%lu", GetCurrentProcessId());
    swprintf(
        mutex_name, sizeof(mutex_name) / sizeof(mutex_name[0]), L"Local\\CCrossInstanceTest%lu", GetCurrentProcessId());

    WNDCLASSW window_class = {
        .lpfnWndProc = test_wnd_proc,
        .hInstance = GetModuleHandleW(NULL),
        .lpszClassName = class_name,
    };
    const WORD atom = (WORD)RegisterClassW(&window_class);
    CHECK(atom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS);

    HWND window =
        CreateWindowExW(0, class_name, L"", WS_OVERLAPPED, 0, 0, 32, 32, NULL, NULL, window_class.hInstance, NULL);
    CHECK(window != NULL);

    CW_Instance primary = {0};
    CW_Instance secondary = {0};
    CHECK(cw_instance_acquire(&primary, mutex_name, class_name, kTestActivateMessage) == CW_INSTANCE_PRIMARY);
    CHECK(primary.mutex != NULL);
    CHECK(cw_instance_acquire(&secondary, mutex_name, class_name, kTestActivateMessage) == CW_INSTANCE_SECONDARY);
    CHECK(secondary.mutex == NULL);

    MSG message;
    CHECK(PeekMessageW(&message, window, kTestActivateMessage, kTestActivateMessage, PM_REMOVE));
    CHECK(message.message == kTestActivateMessage);

    cw_instance_dtor(&primary);
    CHECK(primary.mutex == NULL);
    CHECK(cw_instance_acquire(&primary, mutex_name, class_name, kTestActivateMessage) == CW_INSTANCE_PRIMARY);

    cw_instance_dtor(&primary);
    DestroyWindow(window);
    return 0;
}
