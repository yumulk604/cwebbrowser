cmake_minimum_required(VERSION 3.20)
project(CWebBrowser LANGUAGES CXX)

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(CWebBrowser STATIC CWebBrowser.cpp)

target_compile_options(CWebBrowser PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_include_directories(CWebBrowser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(CWebBrowser PRIVATE
    user32
    ole32
    shlwapi
    windowscodecs
    version
    WebView2LoaderStatic
)
