#include "CWebBrowser.h"

#include <WebView2.h>
#include <wrl.h>

#include <string>
#include <utility>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace
{
    constexpr const wchar_t* kWindowClass = L"WEBBROWSER";

    HINSTANCE g_instance = nullptr;
    HWND g_parent = nullptr;
    HWND g_hostWindow = nullptr;

    RECT g_bounds{};

    ComPtr<ICoreWebView2Environment> g_environment;
    ComPtr<ICoreWebView2Controller> g_controller;
    ComPtr<ICoreWebView2> g_webView;

    std::wstring g_pendingUrl;

    std::wstring Utf8ToWide(const char* text)
    {
        if (!text)
        {
            return {};
        }

        const int required = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
        if (required <= 0)
        {
            return {};
        }

        std::wstring buffer(static_cast<size_t>(required), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, text, -1, buffer.data(), required);
        if (!buffer.empty() && buffer.back() == L'\0')
        {
            buffer.pop_back();
        }
        return buffer;
    }

    void UpdateBounds()
    {
        if (g_controller)
        {
            g_controller->put_Bounds(g_bounds);
        }
    }

    HRESULT NavigatePendingUrl()
    {
        if (!g_webView)
        {
            return E_FAIL;
        }

        if (g_pendingUrl.empty())
        {
            return S_OK;
        }

        const std::wstring url = std::exchange(g_pendingUrl, std::wstring{});
        return g_webView->Navigate(url.c_str());
    }

    HRESULT CreateController()
    {
        if (!g_environment || !g_hostWindow)
        {
            return E_FAIL;
        }

        return g_environment->CreateCoreWebView2Controller(
            g_hostWindow,
            Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT
                {
                    if (FAILED(result) || !controller)
                    {
                        return result;
                    }

                    g_controller = controller;

                    RECT bounds = g_bounds;
                    g_controller->put_Bounds(bounds);

                    g_controller->get_CoreWebView2(&g_webView);
                    if (g_webView)
                    {
                        g_webView->put_DefaultBackgroundColor({255, 255, 255, 255});
                        NavigatePendingUrl();
                    }

                    return S_OK;
                })
                .Get());
    }

    HRESULT EnsureEnvironment()
    {
        if (g_environment)
        {
            return CreateController();
        }

        return CreateCoreWebView2EnvironmentWithOptions(
            nullptr,
            nullptr,
            nullptr,
            Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
                [](HRESULT result, ICoreWebView2Environment* environment) -> HRESULT
                {
                    if (FAILED(result) || !environment)
                    {
                        return result;
                    }

                    g_environment = environment;
                    return CreateController();
                })
                .Get());
    }

    void DestroyController()
    {
        if (g_controller)
        {
            g_controller->Close();
            g_controller.Reset();
        }
        g_webView.Reset();
        g_environment.Reset();
    }

    void CloseWindow()
    {
        if (g_hostWindow)
        {
            DestroyWindow(g_hostWindow);
            g_hostWindow = nullptr;
        }
        g_parent = nullptr;
    }
}

LRESULT CALLBACK WebBrowser_WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_SIZE:
        {
            RECT bounds{};
            GetClientRect(hwnd, &bounds);
            g_bounds = bounds;
            UpdateBounds();
            return 0;
        }
        case WM_CREATE:
            return 0;
        case WM_DESTROY:
            DestroyController();
            return 0;
        default:
            break;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

int WebBrowser_Startup(HINSTANCE hInstance)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
    {
        return 0;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInstance;
    wc.lpfnWndProc = WebBrowser_WindowProc;
    wc.lpszClassName = kWindowClass;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassExW(&wc))
    {
        CoUninitialize();
        return 0;
    }

    g_instance = hInstance;
    return 1;
}

void WebBrowser_Cleanup()
{
    DestroyController();
    if (g_instance)
    {
        UnregisterClassW(kWindowClass, g_instance);
    }
    CoUninitialize();
}

int WebBrowser_Show(HWND parent, const char* addr, const RECT* rcWebBrowser)
{
    if (!rcWebBrowser || !addr)
    {
        return 0;
    }

    g_pendingUrl = Utf8ToWide(addr);

    if (g_hostWindow)
    {
        return SUCCEEDED(NavigatePendingUrl());
    }

    g_parent = parent;
    g_bounds = *rcWebBrowser;

    g_hostWindow = CreateWindowExW(
        0,
        kWindowClass,
        L"WebView2",
        WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE,
        rcWebBrowser->left,
        rcWebBrowser->top,
        rcWebBrowser->right - rcWebBrowser->left,
        rcWebBrowser->bottom - rcWebBrowser->top,
        parent,
        nullptr,
        g_instance,
        nullptr);

    if (!g_hostWindow)
    {
        g_pendingUrl.clear();
        return 0;
    }

    ShowWindow(g_hostWindow, SW_SHOW);
    UpdateWindow(g_hostWindow);

    const HRESULT hr = EnsureEnvironment();
    return SUCCEEDED(hr);
}

void WebBrowser_Move(const RECT* rcWebBrowser)
{
    if (!g_hostWindow || !rcWebBrowser)
    {
        return;
    }

    g_bounds = *rcWebBrowser;
    MoveWindow(
        g_hostWindow,
        rcWebBrowser->left,
        rcWebBrowser->top,
        rcWebBrowser->right - rcWebBrowser->left,
        rcWebBrowser->bottom - rcWebBrowser->top,
        TRUE);
    UpdateBounds();
}

void WebBrowser_Hide()
{
    if (!g_hostWindow)
    {
        return;
    }

    DestroyController();
    CloseWindow();
}

int WebBrowser_IsVisible()
{
    return g_hostWindow != nullptr;
}

const RECT& WebBrowser_GetRect()
{
    return g_bounds;
}

void WebBrowser_Destroy()
{
    WebBrowser_Hide();
}
