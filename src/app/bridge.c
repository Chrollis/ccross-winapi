#include "bridge.h"

#include <commdlg.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "image.h"
#include "path.h"
#include "window_list.h"

typedef struct BridgeBuffer {
    char* data;
    size_t length;
    size_t capacity;
    bool failed;
} BridgeBuffer;

typedef struct JsonInput {
    const char* cursor;
} JsonInput;

static bool bridge_buffer_reserve(BridgeBuffer* buffer, size_t extra) {
    if (buffer->failed) return false;
    if (extra > SIZE_MAX - buffer->length - 1) {
        buffer->failed = true;
        return false;
    }
    const size_t needed = buffer->length + extra + 1;
    if (needed <= buffer->capacity) return true;

    size_t capacity = buffer->capacity == 0 ? 256 : buffer->capacity;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }

    char* data = realloc(buffer->data, capacity);
    if (data == NULL) {
        buffer->failed = true;
        return false;
    }
    buffer->data = data;
    buffer->capacity = capacity;
    return true;
}

static void bridge_buffer_append_bytes(BridgeBuffer* buffer, const char* data, size_t length) {
    if (!bridge_buffer_reserve(buffer, length)) return;
    memcpy(buffer->data + buffer->length, data, length);
    buffer->length += length;
    buffer->data[buffer->length] = '\0';
}

static void bridge_buffer_append_text(BridgeBuffer* buffer, const char* text) {
    bridge_buffer_append_bytes(buffer, text, strlen(text));
}

static void bridge_buffer_append_char(BridgeBuffer* buffer, char value) {
    bridge_buffer_append_bytes(buffer, &value, 1);
}

static void bridge_buffer_append_int(BridgeBuffer* buffer, int value) {
    char text[32];
    const int length = snprintf(text, sizeof(text), "%d", value);
    if (length < 0 || (size_t)length >= sizeof(text)) {
        buffer->failed = true;
        return;
    }
    bridge_buffer_append_bytes(buffer, text, (size_t)length);
}

static void bridge_buffer_append_json_string(BridgeBuffer* buffer, const char* text) {
    bridge_buffer_append_char(buffer, '"');
    for (const unsigned char* cursor = (const unsigned char*)text; *cursor != 0; ++cursor) {
        switch (*cursor) {
            case '"':
                bridge_buffer_append_text(buffer, "\\\"");
                break;
            case '\\':
                bridge_buffer_append_text(buffer, "\\\\");
                break;
            case '\b':
                bridge_buffer_append_text(buffer, "\\b");
                break;
            case '\f':
                bridge_buffer_append_text(buffer, "\\f");
                break;
            case '\n':
                bridge_buffer_append_text(buffer, "\\n");
                break;
            case '\r':
                bridge_buffer_append_text(buffer, "\\r");
                break;
            case '\t':
                bridge_buffer_append_text(buffer, "\\t");
                break;
            default:
                if (*cursor < 0x20) {
                    char escaped[7];
                    snprintf(escaped, sizeof(escaped), "\\u%04x", (unsigned)*cursor);
                    bridge_buffer_append_bytes(buffer, escaped, 6);
                } else {
                    bridge_buffer_append_char(buffer, (char)*cursor);
                }
                break;
        }
    }
    bridge_buffer_append_char(buffer, '"');
}

static char* bridge_wide_to_utf8(const wchar_t* text) {
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, NULL, 0, NULL, NULL);
    if (length <= 0) return NULL;
    char* result = malloc((size_t)length);
    if (result == NULL) return NULL;
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, result, length, NULL, NULL) != length) {
        free(result);
        return NULL;
    }
    return result;
}

static void bridge_buffer_append_json_wstring(BridgeBuffer* buffer, const wchar_t* text) {
    char* utf8 = bridge_wide_to_utf8(text);
    if (utf8 == NULL) {
        buffer->failed = true;
        return;
    }
    bridge_buffer_append_json_string(buffer, utf8);
    free(utf8);
}

static bool bridge_has_extension(const wchar_t* path, const wchar_t* extension) {
    const size_t path_length = wcslen(path);
    const size_t extension_length = wcslen(extension);
    return path_length >= extension_length && _wcsicmp(path + path_length - extension_length, extension) == 0;
}

static char* bridge_image_data_url(const wchar_t* path) {
    if (path == NULL || path[0] == L'\0') return NULL;

    HANDLE file = CreateFileW(
        path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return NULL;

    LARGE_INTEGER size;
    if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0 || size.QuadPart > 32ll * 1024ll * 1024ll) {
        CloseHandle(file);
        return NULL;
    }

    const size_t byte_count = (size_t)size.QuadPart;
    uint8_t* bytes = malloc(byte_count);
    if (bytes == NULL) {
        CloseHandle(file);
        return NULL;
    }

    DWORD read = 0;
    const bool read_ok = ReadFile(file, bytes, (DWORD)byte_count, &read, NULL) && read == byte_count;
    CloseHandle(file);
    if (!read_ok) {
        free(bytes);
        return NULL;
    }

    const char* mime = "application/octet-stream";
    if (bridge_has_extension(path, L".png")) {
        mime = "image/png";
    } else if (bridge_has_extension(path, L".jpg") || bridge_has_extension(path, L".jpeg")) {
        mime = "image/jpeg";
    } else if (bridge_has_extension(path, L".bmp")) {
        mime = "image/bmp";
    } else if (bridge_has_extension(path, L".gif")) {
        mime = "image/gif";
    }

    static const char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const size_t prefix_length = strlen(mime) + 13;
    const size_t encoded_length = ((byte_count + 2) / 3) * 4;
    char* result = malloc(prefix_length + encoded_length + 1);
    if (result == NULL) {
        free(bytes);
        return NULL;
    }

    int prefix = snprintf(result, prefix_length + 1, "data:%s;base64,", mime);
    if (prefix < 0) {
        free(result);
        free(bytes);
        return NULL;
    }

    size_t output = (size_t)prefix;
    for (size_t input = 0; input < byte_count; input += 3) {
        const uint32_t a = bytes[input];
        const uint32_t b = input + 1 < byte_count ? bytes[input + 1] : 0;
        const uint32_t c = input + 2 < byte_count ? bytes[input + 2] : 0;
        result[output++] = base64[(a >> 2) & 0x3F];
        result[output++] = base64[((a & 0x03) << 4) | ((b >> 4) & 0x0F)];
        result[output++] = input + 1 < byte_count ? base64[((b & 0x0F) << 2) | ((c >> 6) & 0x03)] : '=';
        result[output++] = input + 2 < byte_count ? base64[c & 0x3F] : '=';
    }
    result[output] = '\0';
    free(bytes);
    return result;
}

static void bridge_append_color(BridgeBuffer* buffer, CW_Color color) {
    char text[16];
    const int length = snprintf(text, sizeof(text), "\"#%02x%02x%02x\"", color.r, color.g, color.b);
    if (length < 0 || (size_t)length >= sizeof(text)) {
        buffer->failed = true;
        return;
    }
    bridge_buffer_append_bytes(buffer, text, (size_t)length);
}

static void bridge_append_image(BridgeBuffer* buffer, const CW_App* app) {
    wchar_t resolved[MAX_PATH] = {0};
    const bool has_path = app->config.image_path[0] != L'\0';
    if (has_path) {
        cw_path_join(app->executable_dir, app->config.image_path, resolved);
    }

    const int width = app->config.crosshair.image.pixels != NULL ? app->config.crosshair.image.w : 0;
    const int height = app->config.crosshair.image.pixels != NULL ? app->config.crosshair.image.h : 0;
    char* data_url = resolved[0] != L'\0' ? bridge_image_data_url(resolved) : NULL;

    bridge_buffer_append_text(buffer, "{\"path\":");
    bridge_buffer_append_json_wstring(buffer, app->config.image_path);
    bridge_buffer_append_text(buffer, ",\"x\":");
    bridge_buffer_append_int(buffer, app->config.crosshair.image_x);
    bridge_buffer_append_text(buffer, ",\"y\":");
    bridge_buffer_append_int(buffer, app->config.crosshair.image_y);
    bridge_buffer_append_text(buffer, ",\"scaleX\":");
    bridge_buffer_append_int(buffer, app->config.crosshair.image_scale_x);
    bridge_buffer_append_text(buffer, ",\"scaleY\":");
    bridge_buffer_append_int(buffer, app->config.crosshair.image_scale_y);
    bridge_buffer_append_text(buffer, ",\"width\":");
    bridge_buffer_append_int(buffer, width);
    bridge_buffer_append_text(buffer, ",\"height\":");
    bridge_buffer_append_int(buffer, height);
    bridge_buffer_append_text(buffer, ",\"loaded\":");
    bridge_buffer_append_text(buffer, width > 0 && height > 0 ? "true" : "false");
    bridge_buffer_append_text(buffer, ",\"dataUrl\":");
    bridge_buffer_append_json_string(buffer, data_url != NULL ? data_url : "");
    bridge_buffer_append_char(buffer, '}');
    free(data_url);
}

static char* bridge_config_json(const CW_App* app) {
    BridgeBuffer buffer = {0};
    bridge_buffer_append_text(&buffer, "{\"crossEnabled\":");
    bridge_buffer_append_text(&buffer, app->config.cross_enabled ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"offsetX\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.cross_x);
    bridge_buffer_append_text(&buffer, ",\"offsetY\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.cross_y);
    bridge_buffer_append_text(&buffer, ",\"angle\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.angle_deg);

    bridge_buffer_append_text(&buffer, ",\"inner\":{\"enabled\":");
    bridge_buffer_append_text(&buffer, app->config.crosshair.inner_ring.enabled ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"radius\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.inner_ring.radius);
    bridge_buffer_append_text(&buffer, ",\"thickness\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.inner_ring.thickness);
    bridge_buffer_append_text(&buffer, ",\"color\":");
    bridge_append_color(&buffer, app->config.crosshair.inner_ring.color);
    bridge_buffer_append_char(&buffer, '}');

    bridge_buffer_append_text(&buffer, ",\"outer\":{\"enabled\":");
    bridge_buffer_append_text(&buffer, app->config.crosshair.outer_ring.enabled ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"radius\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.outer_ring.radius);
    bridge_buffer_append_text(&buffer, ",\"thickness\":");
    bridge_buffer_append_int(&buffer, app->config.crosshair.outer_ring.thickness);
    bridge_buffer_append_text(&buffer, ",\"color\":");
    bridge_append_color(&buffer, app->config.crosshair.outer_ring.color);
    bridge_buffer_append_char(&buffer, '}');

    const CW_Arm* arms = &app->config.crosshair.arms;
    bridge_buffer_append_text(&buffer, ",\"arms\":{\"enabled\":");
    bridge_buffer_append_text(&buffer, arms->enabled ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"right\":");
    bridge_buffer_append_text(&buffer, arms->right ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"up\":");
    bridge_buffer_append_text(&buffer, arms->up ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"left\":");
    bridge_buffer_append_text(&buffer, arms->left ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"down\":");
    bridge_buffer_append_text(&buffer, arms->down ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"gap\":");
    bridge_buffer_append_int(&buffer, arms->gap);
    bridge_buffer_append_text(&buffer, ",\"length\":");
    bridge_buffer_append_int(&buffer, arms->length);
    bridge_buffer_append_text(&buffer, ",\"thickness\":");
    bridge_buffer_append_int(&buffer, arms->thickness);
    bridge_buffer_append_text(&buffer, ",\"color\":");
    bridge_append_color(&buffer, arms->color);
    bridge_buffer_append_char(&buffer, '}');

    bridge_buffer_append_text(&buffer, ",\"image\":");
    bridge_append_image(&buffer, app);
    bridge_buffer_append_char(&buffer, '}');
    if (buffer.failed) {
        free(buffer.data);
        return NULL;
    }
    return buffer.data;
}

static char* bridge_targets_json(CW_App* app) {
    CW_WindowVector windows = cw_window_vector_ctor();
    if (!cw_window_list_refresh(&windows, app->main_wnd, app->overlay.window)) {
        return NULL;
    }

    BridgeBuffer buffer = {0};
    bridge_buffer_append_char(&buffer, '[');
    for (size_t i = 0; i < windows.size; ++i) {
        const CW_WindowInfo* info = cw_window_vector_get_const(&windows, i);
        if (i != 0) bridge_buffer_append_char(&buffer, ',');
        char id[32];
        snprintf(id, sizeof(id), "%llu", (unsigned long long)(uintptr_t)info->hwnd);
        bridge_buffer_append_text(&buffer, "{\"id\":");
        bridge_buffer_append_json_string(&buffer, id);
        bridge_buffer_append_text(&buffer, ",\"title\":");
        bridge_buffer_append_json_wstring(&buffer, info->title);
        bridge_buffer_append_text(&buffer, ",\"process\":");
        bridge_buffer_append_json_wstring(&buffer, info->process);
        bridge_buffer_append_text(&buffer, ",\"pid\":");
        bridge_buffer_append_int(&buffer, (int)info->process_id);
        bridge_buffer_append_text(&buffer, ",\"width\":");
        bridge_buffer_append_int(&buffer, info->width);
        bridge_buffer_append_text(&buffer, ",\"height\":");
        bridge_buffer_append_int(&buffer, info->height);
        bridge_buffer_append_char(&buffer, '}');
    }
    bridge_buffer_append_char(&buffer, ']');
    cw_window_vector_dtor(&windows);
    if (buffer.failed) {
        free(buffer.data);
        return NULL;
    }
    return buffer.data;
}

static void bridge_skip_ws(JsonInput* input) {
    while (*input->cursor == ' ' || *input->cursor == '\t' || *input->cursor == '\r' || *input->cursor == '\n') {
        ++input->cursor;
    }
}

static bool bridge_parse_bool(JsonInput* input, bool* out) {
    bridge_skip_ws(input);
    if (strncmp(input->cursor, "true", 4) == 0) {
        input->cursor += 4;
        *out = true;
        return true;
    }
    if (strncmp(input->cursor, "false", 5) == 0) {
        input->cursor += 5;
        *out = false;
        return true;
    }
    return false;
}

static bool bridge_parse_integer(JsonInput* input, int* out) {
    bridge_skip_ws(input);
    char* end = NULL;
    errno = 0;
    const long long value = strtoll(input->cursor, &end, 10);
    if (errno != 0 || end == input->cursor || value < INT32_MIN || value > INT32_MAX) {
        return false;
    }
    input->cursor = end;
    *out = (int)value;
    return true;
}

static int bridge_hex_value(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static bool bridge_parse_hex4(JsonInput* input, unsigned* out) {
    unsigned value = 0;
    for (int i = 0; i < 4; ++i) {
        if (input->cursor[i] == '\0') return false;
        const int digit = bridge_hex_value(input->cursor[i]);
        if (digit < 0) return false;
        value = (value << 4) | (unsigned)digit;
    }
    input->cursor += 4;
    *out = value;
    return true;
}

static bool bridge_append_utf8_codepoint(char* out, size_t capacity, size_t* length, unsigned cp) {
    unsigned char bytes[4];
    size_t count = 0;
    if (cp <= 0x7F) {
        bytes[0] = (unsigned char)cp;
        count = 1;
    } else if (cp <= 0x7FF) {
        bytes[0] = (unsigned char)(0xC0 | (cp >> 6));
        bytes[1] = (unsigned char)(0x80 | (cp & 0x3F));
        count = 2;
    } else if (cp <= 0xFFFF) {
        bytes[0] = (unsigned char)(0xE0 | (cp >> 12));
        bytes[1] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
        bytes[2] = (unsigned char)(0x80 | (cp & 0x3F));
        count = 3;
    } else if (cp <= 0x10FFFF) {
        bytes[0] = (unsigned char)(0xF0 | (cp >> 18));
        bytes[1] = (unsigned char)(0x80 | ((cp >> 12) & 0x3F));
        bytes[2] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
        bytes[3] = (unsigned char)(0x80 | (cp & 0x3F));
        count = 4;
    } else {
        return false;
    }
    if (*length + count >= capacity) return false;
    memcpy(out + *length, bytes, count);
    *length += count;
    return true;
}

static bool bridge_parse_string(JsonInput* input, char* out, size_t capacity) {
    bridge_skip_ws(input);
    if (*input->cursor != '"') return false;
    ++input->cursor;
    size_t length = 0;

    while (*input->cursor != '"') {
        const unsigned char value = (unsigned char)*input->cursor++;
        if (value == 0 || value < 0x20) return false;
        if (value != '\\') {
            if (length + 1 >= capacity) return false;
            out[length++] = (char)value;
            continue;
        }

        const char escaped = *input->cursor++;
        switch (escaped) {
            case '"':
            case '\\':
            case '/':
                if (length + 1 >= capacity) return false;
                out[length++] = escaped;
                break;
            case 'b':
            case 'f':
            case 'n':
            case 'r':
            case 't': {
                const char replacement = escaped == 'b'   ? '\b'
                                         : escaped == 'f' ? '\f'
                                         : escaped == 'n' ? '\n'
                                         : escaped == 'r' ? '\r'
                                                          : '\t';
                if (length + 1 >= capacity) return false;
                out[length++] = replacement;
                break;
            }
            case 'u': {
                unsigned cp = 0;
                if (!bridge_parse_hex4(input, &cp)) return false;
                if (cp >= 0xD800 && cp <= 0xDBFF && input->cursor[0] == '\\' && input->cursor[1] == 'u') {
                    input->cursor += 2;
                    unsigned low = 0;
                    if (!bridge_parse_hex4(input, &low) || low < 0xDC00 || low > 0xDFFF) {
                        return false;
                    }
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                }
                if (!bridge_append_utf8_codepoint(out, capacity, &length, cp)) return false;
                break;
            }
            default:
                return false;
        }
    }
    ++input->cursor;
    out[length] = '\0';
    return true;
}

static bool bridge_parse_separator(JsonInput* input, char separator) {
    bridge_skip_ws(input);
    if (*input->cursor != separator) return false;
    ++input->cursor;
    return true;
}

static bool bridge_parse_rgb(JsonInput* input, CW_Color* color) {
    int value = 0;
    if (!bridge_parse_integer(input, &value) || value < 0 || value > 0xFFFFFF) return false;
    *color = (CW_Color){
        .r = (uint8_t)((value >> 16) & 0xFF),
        .g = (uint8_t)((value >> 8) & 0xFF),
        .b = (uint8_t)(value & 0xFF),
        .a = 255,
    };
    return true;
}

static bool bridge_parse_config(const char* request, CW_Config* config) {
    JsonInput input = {.cursor = request};
    if (!bridge_parse_separator(&input, '[')) return false;

    CW_Config parsed;
    cw_config_defaults(&parsed);
    char image_path[MAX_PATH * 4] = {0};

    CW_Cross* cross = &parsed.crosshair;
    if (!bridge_parse_bool(&input, &parsed.cross_enabled) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->cross_x) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->cross_y) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->angle_deg) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->inner_ring.enabled) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->inner_ring.radius) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->inner_ring.thickness) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_rgb(&input, &cross->inner_ring.color) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->outer_ring.enabled) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->outer_ring.radius) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->outer_ring.thickness) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_rgb(&input, &cross->outer_ring.color) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->arms.enabled) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->arms.right) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->arms.up) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->arms.left) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_bool(&input, &cross->arms.down) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->arms.gap) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->arms.length) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->arms.thickness) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_rgb(&input, &cross->arms.color) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_string(&input, image_path, sizeof(image_path)) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->image_x) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->image_y) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->image_scale_x) || !bridge_parse_separator(&input, ',') ||
        !bridge_parse_integer(&input, &cross->image_scale_y) || !bridge_parse_separator(&input, ']')) {
        return false;
    }
    bridge_skip_ws(&input);
    if (*input.cursor != '\0') return false;

    if (image_path[0] != '\0') {
        const int wide_length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, image_path, -1, NULL, 0);
        if (wide_length <= 0 || wide_length > MAX_PATH) return false;
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, image_path, -1, parsed.image_path, MAX_PATH) !=
            wide_length) {
            return false;
        }
    }

    *config = parsed;
    return true;
}

static void bridge_respond(CW_App* app, const char* id, char* json) {
    if (json != NULL) {
        webview_return(app->webview, id, 0, json);
        free(json);
    } else {
        webview_return(app->webview, id, 1, "\"Native request failed\"");
    }
}

static void bridge_target_list(const char* id, const char* request, void* arg) {
    (void)request;
    CW_App* app = arg;
    bridge_respond(app, id, bridge_targets_json(app));
}

static void bridge_target_select(const char* id, const char* request, void* arg) {
    CW_App* app = arg;
    JsonInput input = {.cursor = request};
    char value[64] = {0};
    bool ok = bridge_parse_separator(&input, '[') && bridge_parse_string(&input, value, sizeof(value)) &&
              bridge_parse_separator(&input, ']');
    if (ok) {
        bridge_skip_ws(&input);
        ok = *input.cursor == '\0';
    }

    HWND hwnd = NULL;
    if (ok) {
        char* end = NULL;
        errno = 0;
        const unsigned long long parsed = strtoull(value, &end, 10);
        if (errno != 0 || end == value || *end != '\0') {
            ok = false;
        } else {
            hwnd = (HWND)(uintptr_t)parsed;
            ok = cw_app_set_target(app, hwnd);
        }
    }
    webview_return(app->webview, id, 0, ok ? "true" : "false");
}

static void bridge_config_get(const char* id, const char* request, void* arg) {
    (void)request;
    CW_App* app = arg;
    bridge_respond(app, id, bridge_config_json(app));
}

static char* bridge_image_result(const wchar_t* path, bool canceled) {
    BridgeBuffer buffer = {0};
    bridge_buffer_append_text(&buffer, "{\"canceled\":");
    bridge_buffer_append_text(&buffer, canceled ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"path\":");
    bridge_buffer_append_json_wstring(&buffer, canceled ? L"" : path);
    bridge_buffer_append_text(&buffer, ",\"loaded\":false,\"width\":0,\"height\":0,\"dataUrl\":\"\"}");
    if (buffer.failed) {
        free(buffer.data);
        return NULL;
    }
    return buffer.data;
}

static void bridge_image_browse(const char* id, const char* request, void* arg) {
    (void)request;
    CW_App* app = arg;
    wchar_t path[MAX_PATH] = {0};
    static const wchar_t filter[] = L"Image files\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0All files\0*.*\0";
    OPENFILENAMEW dialog = {
        .lStructSize = sizeof(dialog),
        .hwndOwner = app->main_wnd,
        .lpstrFilter = filter,
        .lpstrFile = path,
        .nMaxFile = (DWORD)(sizeof(path) / sizeof(path[0])),
        .Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
    };
    if (!GetOpenFileNameW(&dialog)) {
        bridge_respond(app, id, bridge_image_result(L"", true));
        return;
    }

    BridgeBuffer buffer = {0};
    CW_Image image = {0};
    const bool loaded = cw_image_load_wic(path, &image);
    const int width = loaded ? image.w : 0;
    const int height = loaded ? image.h : 0;
    cw_image_dtor(&image);
    char* data_url = bridge_image_data_url(path);

    bridge_buffer_append_text(&buffer, "{\"canceled\":false,\"path\":");
    bridge_buffer_append_json_wstring(&buffer, path);
    bridge_buffer_append_text(&buffer, ",\"loaded\":");
    bridge_buffer_append_text(&buffer, loaded ? "true" : "false");
    bridge_buffer_append_text(&buffer, ",\"width\":");
    bridge_buffer_append_int(&buffer, width);
    bridge_buffer_append_text(&buffer, ",\"height\":");
    bridge_buffer_append_int(&buffer, height);
    bridge_buffer_append_text(&buffer, ",\"dataUrl\":");
    bridge_buffer_append_json_string(&buffer, data_url != NULL ? data_url : "");
    bridge_buffer_append_char(&buffer, '}');
    free(data_url);
    bridge_respond(app, id, buffer.failed ? NULL : buffer.data);
}

static void bridge_config_save(const char* id, const char* request, void* arg) {
    CW_App* app = arg;
    CW_Config config;
    if (!bridge_parse_config(request, &config)) {
        webview_return(app->webview, id, 0, "{\"ok\":false,\"error\":\"Invalid configuration request\"}");
        return;
    }

    if (!cw_app_apply_config(app, &config)) {
        webview_return(app->webview, id, 0, "{\"ok\":false,\"error\":\"Save failed\"}");
        return;
    }

    BridgeBuffer buffer = {0};
    bridge_buffer_append_text(&buffer, "{\"ok\":true,\"image\":");
    bridge_append_image(&buffer, app);
    bridge_buffer_append_char(&buffer, '}');
    bridge_respond(app, id, buffer.failed ? NULL : buffer.data);
}

static void bridge_open_config_folder(const char* id, const char* request, void* arg) {
    (void)request;
    CW_App* app = arg;
    webview_return(app->webview, id, 0, cw_app_open_config_folder(app) ? "true" : "false");
}

static void bridge_ui_ready(const char* id, const char* request, void* arg) {
    (void)request;
    CW_App* app = arg;
    cw_app_reveal_ui(app);
    webview_return(app->webview, id, 0, "");
}

bool cw_bridge_init(CW_App* app) {
    if (app == NULL || app->webview == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const struct {
        const char* name;
        void (*callback)(const char*, const char*, void*);
    } bindings[] = {
        {"ccross_target_list", bridge_target_list},   {"ccross_target_select", bridge_target_select},
        {"ccross_config_get", bridge_config_get},     {"ccross_config_save", bridge_config_save},
        {"ccross_image_browse", bridge_image_browse}, {"ccross_open_config_folder", bridge_open_config_folder},
        {"ccross_ui_ready", bridge_ui_ready},
    };
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i) {
        if (WEBVIEW_FAILED(webview_bind(app->webview, bindings[i].name, bindings[i].callback, app))) {
            SetLastError(ERROR_GEN_FAILURE);
            return false;
        }
    }
    return true;
}
