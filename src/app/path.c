#include "path.h"

#include <shlobj.h>
#include <string.h>
#include <wchar.h>

static bool path_is_absolute(const wchar_t* path) {
    if (path[0] == L'\\' && path[1] == L'\\') return true;
    const bool drive_letter =
        (path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z');
    return drive_letter && path[1] == L':' && (path[2] == L'\\' || path[2] == L'/');
}

bool cw_path_executable_dir(wchar_t out[MAX_PATH]) {
    wchar_t module_path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(NULL, module_path, MAX_PATH);
    if (length == 0) return false;
    if (length == MAX_PATH) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return false;
    }

    size_t dir_length = length;
    while (dir_length > 0 && module_path[dir_length - 1] != L'\\' &&
           module_path[dir_length - 1] != L'/') {
        --dir_length;
    }
    if (dir_length == 0) {
        SetLastError(ERROR_BAD_PATHNAME);
        return false;
    }

    memcpy(out, module_path, dir_length * sizeof(wchar_t));
    out[dir_length] = L'\0';
    return true;
}

bool cw_path_join(const wchar_t* base, const wchar_t* path, wchar_t out[MAX_PATH]) {
    if (base == NULL || path == NULL || path[0] == L'\0') {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const size_t path_length = wcslen(path);
    if (path_is_absolute(path)) {
        if (path_length >= MAX_PATH) {
            SetLastError(ERROR_FILENAME_EXCED_RANGE);
            return false;
        }
        memcpy(out, path, (path_length + 1) * sizeof(wchar_t));
        return true;
    }

    const size_t base_length = wcslen(base);
    const bool needs_separator =
        base_length > 0 && base[base_length - 1] != L'\\' && base[base_length - 1] != L'/';
    const size_t total_length = base_length + (needs_separator ? 1u : 0u) + path_length;
    if (total_length >= MAX_PATH) {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return false;
    }

    memcpy(out, base, base_length * sizeof(wchar_t));
    size_t offset = base_length;
    if (needs_separator) out[offset++] = L'\\';
    memcpy(out + offset, path, (path_length + 1) * sizeof(wchar_t));
    return true;
}

bool cw_path_parent(const wchar_t* path, wchar_t out[MAX_PATH]) {
    if (path == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const size_t length = wcslen(path);
    size_t parent_length = length;
    while (parent_length > 0 && path[parent_length - 1] != L'\\' &&
           path[parent_length - 1] != L'/') {
        --parent_length;
    }
    if (parent_length == 0) {
        SetLastError(ERROR_BAD_PATHNAME);
        return false;
    }
    if (parent_length > 1) --parent_length;
    if (parent_length >= MAX_PATH) {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return false;
    }

    memcpy(out, path, parent_length * sizeof(wchar_t));
    out[parent_length] = L'\0';
    return true;
}

static bool path_create_directory(const wchar_t* path) {
    if (CreateDirectoryW(path, NULL)) return true;
    const DWORD error = GetLastError();
    if (error == ERROR_ALREADY_EXISTS) return true;
    SetLastError(error);
    return false;
}

bool cw_path_config_file(wchar_t out[MAX_PATH]) {
    PWSTR appdata = NULL;
    const HRESULT result =
        SHGetKnownFolderPath(&FOLDERID_RoamingAppData, KF_FLAG_CREATE, NULL, &appdata);
    if (FAILED(result)) {
        SetLastError(HRESULT_CODE(result));
        return false;
    }

    wchar_t vendor_dir[MAX_PATH];
    if (!cw_path_join(appdata, L"Chrollis", vendor_dir) ||
        !path_create_directory(vendor_dir)) {
        const DWORD error = GetLastError();
        CoTaskMemFree(appdata);
        SetLastError(error);
        return false;
    }

    wchar_t config_dir[MAX_PATH];
    if (!cw_path_join(vendor_dir, L"CCross", config_dir) ||
        !path_create_directory(config_dir) ||
        !cw_path_join(config_dir, L"ccross.ini", out)) {
        const DWORD error = GetLastError();
        CoTaskMemFree(appdata);
        SetLastError(error);
        return false;
    }

    CoTaskMemFree(appdata);
    return true;
}
