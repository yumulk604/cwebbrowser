# CWebBrowser

Modernized Win32 browser host that embeds the Chromium-based Microsoft Edge WebView2 control while keeping the original
C API surface. The project now builds with `clang++` and CMake for a clean developer experience.

## Building with clang and WebView2

1. Install the [WebView2 SDK](https://learn.microsoft.com/microsoft-edge/webview2/) and note the SDK root directory.
2. Configure CMake with clang and the SDK paths:
   ```powershell
   cmake -S . -B build -G "Ninja" -DWEBVIEW2_SDK_DIR="C:/Program Files (x86)/Microsoft WebView2 SDK" \
         -DWEBVIEW2_LOADER_LIB="C:/Program Files (x86)/Microsoft WebView2 SDK/build/native/x64/WebView2LoaderStatic.lib"
   ```
3. Build the executable:
   ```powershell
   cmake --build build
   ```

The generated `cwebbrowser` executable hosts a WebView2 instance inside a child window that you can show, move, or hide
through the `WebBrowser_*` APIs.
