#include "path.h"

#include <stdio.h>
#include <wchar.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

int main(void) {
    wchar_t executable_dir[MAX_PATH];
    CHECK(cw_path_executable_dir(executable_dir));
    CHECK(executable_dir[0] != L'\0');

    wchar_t joined[MAX_PATH];
    CHECK(cw_path_join(L"C:\\base", L"child\\file.png", joined));
    CHECK(wcscmp(joined, L"C:\\base\\child\\file.png") == 0);

    CHECK(cw_path_join(L"C:\\base\\", L"child\\file.png", joined));
    CHECK(wcscmp(joined, L"C:\\base\\child\\file.png") == 0);

    CHECK(cw_path_join(L"C:\\base", L"D:\\absolute.png", joined));
    CHECK(wcscmp(joined, L"D:\\absolute.png") == 0);

    wchar_t parent[MAX_PATH];
    CHECK(cw_path_parent(L"C:\\base\\child\\file.png", parent));
    CHECK(wcscmp(parent, L"C:\\base\\child") == 0);

    wchar_t config_file[MAX_PATH];
    CHECK(cw_path_config_file(config_file));
    CHECK(wcsstr(config_file, L"Chrollis\\CCross\\ccross.ini") != NULL);

    wchar_t too_long[MAX_PATH];
    for (int i = 0; i < MAX_PATH - 1; ++i) too_long[i] = L'a';
    too_long[MAX_PATH - 1] = L'\0';
    CHECK(!cw_path_join(L"C:\\base", too_long, joined));
    CHECK(GetLastError() == ERROR_FILENAME_EXCED_RANGE);
    return 0;
}
