cmake_minimum_required(VERSION 3.20)
project(EvitaniaExternal CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(EvitaniaExternal WIN32
    src/main.cpp
    src/memory.cpp
    src/game.cpp
    src/overlay.cpp
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/backends/imgui_impl_win32.cpp
    third_party/imgui/backends/imgui_impl_dx11.cpp
)

target_include_directories(EvitaniaExternal PRIVATE
    include
    third_party/imgui
    third_party/imgui/backends
)

target_link_libraries(EvitaniaExternal PRIVATE d3d11 d3dcompiler dxgi dwmapi gdi32 user32 kernel32)
