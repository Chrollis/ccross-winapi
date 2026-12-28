#include "window_list.h"

#include <stdio.h>
#include <wchar.h>

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

static LRESULT CALLBACK test_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int main(void) {
    WNDCLASSW window_class = {
        .lpfnWndProc = test_wnd_proc,
        .hInstance = GetModuleHandleW(NULL),
        .lpszClassName = L"CCrossWindowListTest",
    };
    const WORD atom = (WORD)RegisterClassW(&window_class);
    CHECK(atom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS);

    HWND window = CreateWindowExW(
        0, L"CCrossWindowListTest", L"Window List Test", WS_OVERLAPPED, 0, 0, 100, 80, NULL, NULL,
        window_class.hInstance, NULL);
    CHECK(window != NULL);
    ShowWindow(window, SW_SHOWNA);

    CW_WindowVector windows = cw_window_vector_ctor();
    CHECK(cw_window_list_refresh(&windows, NULL, NULL));

    const CW_WindowInfo* found = NULL;
    for (size_t i = 0; i < windows.size; ++i) {
        const CW_WindowInfo* info = cw_window_vector_get_const(&windows, i);
        if (info->hwnd == window) {
            found = info;
            break;
        }
    }
    CHECK(found != NULL);
    CHECK(wcscmp(found->title, L"Window List Test") == 0);
    RECT client;
    CHECK(GetClientRect(window, &client));
    CHECK(found->width == client.right - client.left);
    CHECK(found->height == client.bottom - client.top);
    CHECK(found->process[0] != L'\0');
    CHECK(found->process_id == GetCurrentProcessId());

    CHECK(cw_window_list_refresh(&windows, window, NULL));
    for (size_t i = 0; i < windows.size; ++i) {
        CHECK(cw_window_vector_get_const(&windows, i)->hwnd != window);
    }

    cw_window_vector_dtor(&windows);
    DestroyWindow(window);
    return 0;
}
