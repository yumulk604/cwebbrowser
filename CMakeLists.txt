cmake_minimum_required(VERSION 3.20)
project(CWebBrowser LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER clang++)
endif()

add_executable(cwebbrowser CWebBrowser.cpp)

target_compile_options(cwebbrowser PRIVATE -Wall -Wextra -Wpedantic)

set(WEBVIEW2_SDK_DIR $ENV{WEBVIEW2_SDK_DIR} CACHE PATH "Path to the WebView2 SDK root")
set(WEBVIEW2_LOADER_LIB "" CACHE FILEPATH "Path to WebView2LoaderStatic.lib or WebView2Loader.dll.lib")

if (WEBVIEW2_SDK_DIR)
    target_include_directories(cwebbrowser PRIVATE
        ${WEBVIEW2_SDK_DIR}
        ${WEBVIEW2_SDK_DIR}/include)
endif()

if (WEBVIEW2_LOADER_LIB)
    target_link_libraries(cwebbrowser PRIVATE ${WEBVIEW2_LOADER_LIB})
endif()

target_link_libraries(cwebbrowser PRIVATE user32 ole32 gdi32)

target_link_options(cwebbrowser PRIVATE /SUBSYSTEM:WINDOWS)
