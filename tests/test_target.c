#include "target.h"

#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static LRESULT CALLBACK test_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int main(void) {
    WNDCLASSW window_class = {
        .lpfnWndProc = test_wnd_proc,
        .hInstance = GetModuleHandleW(NULL),
        .lpszClassName = L"CCrossTargetTest",
    };
    const WORD atom = (WORD)RegisterClassW(&window_class);
    CHECK(atom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS);

    HWND window = CreateWindowExW(
        0, L"CCrossTargetTest", L"", WS_OVERLAPPED,
        0, 0, 64, 64, NULL, NULL, window_class.hInstance, NULL);
    CHECK(window != NULL);

    CW_Target target = {0};
    CHECK(cw_target_ctor(&target, window, WM_APP + 1, window));
    CHECK(target.window == window);
    CHECK(target.foreground_hook != NULL);
    CHECK(target.object_hook != NULL);
    CHECK(!cw_target_is_foreground(&target));

    CHECK(!cw_target_set(&target, (HWND)(uintptr_t)1));
    CHECK(target.window == window);
    CHECK(target.object_hook != NULL);

    cw_target_clear(&target);
    CHECK(target.window == NULL);
    CHECK(target.object_hook == NULL);

    CHECK(cw_target_set(&target, window));
    CHECK(target.window == window);
    CHECK(target.object_hook != NULL);

    cw_target_dtor(&target);
    CHECK(target.window == NULL);
    CHECK(target.foreground_hook == NULL);
    CHECK(target.object_hook == NULL);

    DestroyWindow(window);
    return 0;
}
