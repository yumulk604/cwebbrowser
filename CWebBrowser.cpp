#include "CWebBrowser.h"

#include <WebView2.h>
#include <wrl/client.h>

#include <future>
#include <string>
#include <string_view>

namespace {

using Microsoft::WRL::ComPtr;

HINSTANCE g_instance = nullptr;
HWND g_parent = nullptr;
RECT g_rect{};
bool g_visible = false;
bool g_comInitialized = false;

ComPtr<ICoreWebView2Environment> g_environment;
ComPtr<ICoreWebView2Controller> g_controller;
ComPtr<ICoreWebView2> g_webview;

std::wstring Widen(std::string_view value) {
    if (value.empty()) {
        return std::wstring{};
    }

    const int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (sizeNeeded <= 0) {
        return std::wstring{};
    }

    std::wstring result(static_cast<size_t>(sizeNeeded), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), result.data(), sizeNeeded);
    return result;
}

HRESULT CreateEnvironmentIfNeeded() {
    if (g_environment) {
        return S_OK;
    }

    std::promise<HRESULT> initPromise;
    auto initFuture = initPromise.get_future();

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        nullptr,
        nullptr,
        Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [&initPromise](HRESULT result, ICoreWebView2Environment *environment) -> HRESULT {
                if (SUCCEEDED(result)) {
                    g_environment = environment;
                }
                initPromise.set_value(result);
                return S_OK;
            })
            .Get());

    if (FAILED(hr)) {
        return hr;
    }

    return initFuture.get();
}

HRESULT CreateControllerIfNeeded(HWND parent, const RECT &bounds) {
    if (g_controller) {
        return S_OK;
    }

    if (FAILED(CreateEnvironmentIfNeeded())) {
        return E_FAIL;
    }

    std::promise<HRESULT> controllerPromise;
    auto controllerFuture = controllerPromise.get_future();

    HRESULT hr = g_environment->CreateCoreWebView2Controller(
        parent,
        Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [&controllerPromise, &bounds](HRESULT result, ICoreWebView2Controller *controller) -> HRESULT {
                if (SUCCEEDED(result) && controller != nullptr) {
                    g_controller = controller;
                    g_controller->put_Bounds(bounds);
                    controller->get_CoreWebView2(&g_webview);
                }
                controllerPromise.set_value(result);
                return S_OK;
            })
            .Get());

    if (FAILED(hr)) {
        return hr;
    }

    hr = controllerFuture.get();
    if (SUCCEEDED(hr) && g_controller) {
        g_controller->put_IsVisible(TRUE);
        g_visible = true;
    }

    return hr;
}

}  // namespace

extern "C" {

int WebBrowser_Startup(HINSTANCE hInstance) {
    g_instance = hInstance;

    if (!g_comInitialized) {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(hr)) {
            return hr;
        }
        g_comInitialized = true;
    }

    SetRectEmpty(&g_rect);
    return S_OK;
}

void WebBrowser_Cleanup() {
    g_webview.Reset();
    g_controller.Reset();
    g_environment.Reset();

    if (g_comInitialized) {
        CoUninitialize();
        g_comInitialized = false;
    }

    g_visible = false;
    SetRectEmpty(&g_rect);
    g_parent = nullptr;
    g_instance = nullptr;
}

void WebBrowser_Destroy() {
    WebBrowser_Cleanup();
}

int WebBrowser_Show(HWND parent, const char *addr, const RECT *rcWebBrowser) {
    if (parent == nullptr || addr == nullptr) {
        return E_INVALIDARG;
    }

    RECT bounds = {};
    if (rcWebBrowser) {
        bounds = *rcWebBrowser;
    } else {
        GetClientRect(parent, &bounds);
    }

    g_parent = parent;
    g_rect = bounds;

    HRESULT hr = CreateControllerIfNeeded(parent, bounds);
    if (FAILED(hr)) {
        return hr;
    }

    const std::wstring url = Widen(addr);
    if (g_webview) {
        g_webview->Navigate(url.c_str());
    }

    g_visible = true;
    g_controller->put_IsVisible(TRUE);
    return S_OK;
}

void WebBrowser_Hide() {
    if (g_controller) {
        g_controller->put_IsVisible(FALSE);
    }
    g_visible = false;
}

void WebBrowser_Move(const RECT *rcWebBrowser) {
    if (!rcWebBrowser || !g_controller) {
        return;
    }

    g_rect = *rcWebBrowser;
    g_controller->put_Bounds(*rcWebBrowser);
}

int WebBrowser_IsVisible() {
    return g_visible ? 1 : 0;
}

const RECT *WebBrowser_GetRect() {
    return &g_rect;
}

}  // extern "C"
