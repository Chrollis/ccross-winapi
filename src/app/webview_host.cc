#include "webview_host.h"

#include <WebView2.h>

extern "C" bool cw_webview_host_folder(webview_t instance, const wchar_t* host_name, const wchar_t* folder_path) {
    if (instance == nullptr || host_name == nullptr || folder_path == nullptr) {
        return false;
    }

    auto* controller = static_cast<ICoreWebView2Controller*>(
        webview_get_native_handle(instance, WEBVIEW_NATIVE_HANDLE_KIND_BROWSER_CONTROLLER));
    if (controller == nullptr) return false;

    ICoreWebView2* webview = nullptr;
    if (FAILED(controller->get_CoreWebView2(&webview)) || webview == nullptr) {
        return false;
    }

    ICoreWebView2_3* webview3 = nullptr;
    HRESULT result = webview->QueryInterface(IID_ICoreWebView2_3, reinterpret_cast<void**>(&webview3));
    if (SUCCEEDED(result) && webview3 != nullptr) {
        result = webview3->SetVirtualHostNameToFolderMapping(
            host_name, folder_path, COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
        webview3->Release();
    }
    webview->Release();
    return SUCCEEDED(result);
}
