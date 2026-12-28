#pragma once
#include "webview/webview.h"

#ifdef __cplusplus
extern "C" {
#endif

bool cw_webview_host_folder(webview_t instance, const wchar_t* host_name, const wchar_t* folder_path);

#ifdef __cplusplus
}
#endif
