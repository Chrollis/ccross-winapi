#pragma once
#include <stdint.h>
#include "webview/webview.h"

#ifdef __cplusplus
extern "C" {
#endif

bool cw_webview_host_folder(webview_t instance, const wchar_t* host_name, const wchar_t* folder_path);
bool cw_webview_set_default_background(webview_t instance, uint8_t a, uint8_t r, uint8_t g, uint8_t b);

#ifdef __cplusplus
}
#endif
