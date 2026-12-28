#include "config.h"
#include "cw_exception.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

void cw_config_defaults(CW_Config* cfg) {
    CW_DEBUG(cfg != NULL);
    const CW_Color green = {0, 255, 0, 255};
    cfg->cross_enabled = true;
    cfg->crosshair = (CW_Cross){
        .inner_ring =
            {
                .enabled = true,
                .radius = 1,
                .thickness = 2,
                .color = green,
            },
        .arms =
            {
                .enabled = true,
                .right = true,
                .up = true,
                .left = true,
                .down = true,
                .gap = 5,
                .length = 18,
                .thickness = 2,
                .color = green,
            },
        .outer_ring =
            {
                .enabled = true,
                .radius = 20,
                .thickness = 2,
                .color = green,
            },
        .image_scale_x = 100,
        .image_scale_y = 100,
    };
    cfg->image_path[0] = L'\0';
}

static int config_read_int(LPCWSTR path, LPCWSTR section, LPCWSTR key, int fallback) {
    wchar_t text[64] = {0};
    GetPrivateProfileStringW(section, key, L"", text, (DWORD)(sizeof(text) / sizeof(text[0])), path);

    wchar_t* end = NULL;
    errno = 0;
    const long long value = wcstoll(text, &end, 10);
    if (errno != 0 || end == text || value < INT_MIN || value > INT_MAX) return fallback;
    while (iswspace(*end)) ++end;
    return *end == L'\0' ? (int)value : fallback;
}

static bool config_read_bool(LPCWSTR path, LPCWSTR section, LPCWSTR key, bool fallback) {
    wchar_t text[64] = {0};
    GetPrivateProfileStringW(section, key, L"", text, (DWORD)(sizeof(text) / sizeof(text[0])), path);
    if (_wcsicmp(text, L"true") == 0 || wcscmp(text, L"1") == 0) {
        return true;
    }
    if (_wcsicmp(text, L"false") == 0 || wcscmp(text, L"0") == 0) {
        return false;
    }
    return fallback;
}

static CW_Color config_read_color(LPCWSTR path, LPCWSTR section, LPCWSTR key, CW_Color fallback) {
    wchar_t text[16] = {0};
    GetPrivateProfileStringW(section, key, L"", text, (DWORD)(sizeof(text) / sizeof(text[0])), path);
    if (wcslen(text) != 9 || text[0] != L'#') return fallback;

    wchar_t* end = NULL;
    errno = 0;
    const unsigned long value = wcstoul(text + 1, &end, 16);
    if (errno != 0 || end != text + 9 || value > UINT32_MAX) return fallback;

    return (CW_Color){
        .r = (uint8_t)((value >> 24) & 0xFFu),
        .g = (uint8_t)((value >> 16) & 0xFFu),
        .b = (uint8_t)((value >> 8) & 0xFFu),
        .a = (uint8_t)(value & 0xFFu),
    };
}

static void config_load_ring(LPCWSTR path, LPCWSTR section, CW_Ring* ring) {
    ring->enabled = config_read_bool(path, section, L"enabled", ring->enabled);
    ring->radius = config_read_int(path, section, L"radius", ring->radius);
    ring->thickness = config_read_int(path, section, L"thickness", ring->thickness);
    ring->color = config_read_color(path, section, L"color", ring->color);
}

static void config_load_arms(LPCWSTR path, CW_Arm* arms) {
    arms->enabled = config_read_bool(path, L"arms", L"enabled", arms->enabled);
    arms->right = config_read_bool(path, L"arms", L"right", arms->right);
    arms->up = config_read_bool(path, L"arms", L"up", arms->up);
    arms->left = config_read_bool(path, L"arms", L"left", arms->left);
    arms->down = config_read_bool(path, L"arms", L"down", arms->down);
    arms->gap = config_read_int(path, L"arms", L"gap", arms->gap);
    arms->length = config_read_int(path, L"arms", L"length", arms->length);
    arms->thickness = config_read_int(path, L"arms", L"thickness", arms->thickness);
    arms->color = config_read_color(path, L"arms", L"color", arms->color);
}

static void config_read_path(LPCWSTR path, wchar_t out[MAX_PATH]) {
    wchar_t text[MAX_PATH + 1] = {0};
    const DWORD length = GetPrivateProfileStringW(
        L"crosshair", L"image_path", L"", text, (DWORD)(sizeof(text) / sizeof(text[0])), path);
    if (length < MAX_PATH) {
        memcpy(out, text, ((size_t)length + 1) * sizeof(wchar_t));
    } else {
        out[0] = L'\0';
    }
}

static bool config_append(wchar_t* buffer, size_t capacity, size_t* length, const wchar_t* format, ...) {
    if (*length >= capacity) return false;

    va_list args;
    va_start(args, format);
    const int written = vswprintf(buffer + *length, capacity - *length, format, args);
    va_end(args);
    if (written < 0) return false;

    const size_t count = (size_t)written;
    if (count >= capacity - *length) return false;
    *length += count;
    return true;
}

static bool config_append_ring(
    wchar_t* buffer, size_t capacity, size_t* length, const wchar_t* section, const CW_Ring* ring) {
    return config_append(buffer, capacity, length, L"[%ls]\r\n", section) &&
           config_append(buffer, capacity, length, L"enabled=%d\r\n", ring->enabled ? 1 : 0) &&
           config_append(buffer, capacity, length, L"radius=%d\r\n", ring->radius) &&
           config_append(buffer, capacity, length, L"thickness=%d\r\n", ring->thickness) &&
           config_append(
               buffer, capacity, length, L"color=#%02X%02X%02X%02X\r\n\r\n", (unsigned)ring->color.r,
               (unsigned)ring->color.g, (unsigned)ring->color.b, (unsigned)ring->color.a);
}

static bool config_append_arms(wchar_t* buffer, size_t capacity, size_t* length, const CW_Arm* arms) {
    return config_append(buffer, capacity, length, L"[arms]\r\n") &&
           config_append(buffer, capacity, length, L"enabled=%d\r\n", arms->enabled ? 1 : 0) &&
           config_append(buffer, capacity, length, L"right=%d\r\n", arms->right ? 1 : 0) &&
           config_append(buffer, capacity, length, L"up=%d\r\n", arms->up ? 1 : 0) &&
           config_append(buffer, capacity, length, L"left=%d\r\n", arms->left ? 1 : 0) &&
           config_append(buffer, capacity, length, L"down=%d\r\n", arms->down ? 1 : 0) &&
           config_append(buffer, capacity, length, L"gap=%d\r\n", arms->gap) &&
           config_append(buffer, capacity, length, L"length=%d\r\n", arms->length) &&
           config_append(buffer, capacity, length, L"thickness=%d\r\n", arms->thickness) &&
           config_append(
               buffer, capacity, length, L"color=#%02X%02X%02X%02X\r\n\r\n", (unsigned)arms->color.r,
               (unsigned)arms->color.g, (unsigned)arms->color.b, (unsigned)arms->color.a);
}

bool cw_config_load(LPCWSTR path, CW_Config* cfg) {
    CW_DEBUG(path != NULL && cfg != NULL);

    CW_Config loaded;
    cw_config_defaults(&loaded);

    const DWORD attributes = GetFileAttributesW(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) {
            *cfg = loaded;
            return true;
        }
        SetLastError(error);
        return false;
    }
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        SetLastError(ERROR_FILE_INVALID);
        return false;
    }

    loaded.cross_enabled = config_read_bool(path, L"crosshair", L"enabled", loaded.cross_enabled);
    config_read_path(path, loaded.image_path);

    CW_Cross* cross = &loaded.crosshair;
    cross->angle_deg = config_read_int(path, L"crosshair", L"angle_deg", cross->angle_deg);
    cross->image_x = config_read_int(path, L"crosshair", L"image_x", cross->image_x);
    cross->image_y = config_read_int(path, L"crosshair", L"image_y", cross->image_y);
    cross->image_scale_x =
        config_read_int(path, L"crosshair", L"image_scale_x", cross->image_scale_x);
    cross->image_scale_y =
        config_read_int(path, L"crosshair", L"image_scale_y", cross->image_scale_y);
    cross->cross_x = config_read_int(path, L"crosshair", L"cross_x", cross->cross_x);
    cross->cross_y = config_read_int(path, L"crosshair", L"cross_y", cross->cross_y);
    config_load_ring(path, L"inner_ring", &cross->inner_ring);
    config_load_arms(path, &cross->arms);
    config_load_ring(path, L"outer_ring", &cross->outer_ring);

    *cfg = loaded;
    return true;
}

bool cw_config_save(LPCWSTR path, const CW_Config* cfg) {
    CW_DEBUG(path != NULL && cfg != NULL);

    size_t image_path_length = 0;
    while (image_path_length < MAX_PATH && cfg->image_path[image_path_length] != L'\0') {
        ++image_path_length;
    }
    if (image_path_length == MAX_PATH) {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return false;
    }

    wchar_t text[4096];
    size_t length = 1;
    text[0] = 0xFEFF;
    if (!config_append(text, sizeof(text) / sizeof(text[0]), &length, L"[crosshair]\r\n") ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"enabled=%d\r\n", cfg->cross_enabled ? 1 : 0) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"image_path=%ls\r\n", cfg->image_path) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"angle_deg=%d\r\n", cfg->crosshair.angle_deg) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"cross_x=%d\r\n", cfg->crosshair.cross_x) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"cross_y=%d\r\n", cfg->crosshair.cross_y) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"image_x=%d\r\n", cfg->crosshair.image_x) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"image_y=%d\r\n", cfg->crosshair.image_y) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"image_scale_x=%d\r\n",
            cfg->crosshair.image_scale_x) ||
        !config_append(
            text, sizeof(text) / sizeof(text[0]), &length, L"image_scale_y=%d\r\n\r\n",
            cfg->crosshair.image_scale_y) ||
        !config_append_ring(
            text, sizeof(text) / sizeof(text[0]), &length, L"inner_ring", &cfg->crosshair.inner_ring) ||
        !config_append_arms(text, sizeof(text) / sizeof(text[0]), &length, &cfg->crosshair.arms) ||
        !config_append_ring(
            text, sizeof(text) / sizeof(text[0]), &length, L"outer_ring", &cfg->crosshair.outer_ring)) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return false;
    }

    wchar_t temp_path[MAX_PATH + 8];
    const int temp_length = swprintf(temp_path, sizeof(temp_path) / sizeof(temp_path[0]), L"%ls.tmp", path);
    if (temp_length < 0 || (size_t)temp_length >= sizeof(temp_path) / sizeof(temp_path[0])) {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return false;
    }

    HANDLE file = CreateFileW(temp_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;

    DWORD error = ERROR_SUCCESS;
    const DWORD byte_count = (DWORD)(length * sizeof(wchar_t));
    DWORD written = 0;
    if (!WriteFile(file, text, byte_count, &written, NULL) || written != byte_count) {
        error = GetLastError();
        if (error == ERROR_SUCCESS) error = ERROR_WRITE_FAULT;
    }
    if (error == ERROR_SUCCESS && !FlushFileBuffers(file)) {
        error = GetLastError();
    }
    if (!CloseHandle(file) && error == ERROR_SUCCESS) {
        error = GetLastError();
    }
    if (error != ERROR_SUCCESS) goto fail;

    if (!MoveFileExW(temp_path, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = GetLastError();
        goto fail;
    }
    return true;

fail:
    if (error == ERROR_SUCCESS) error = ERROR_WRITE_FAULT;
    DeleteFileW(temp_path);
    SetLastError(error);
    return false;
}
