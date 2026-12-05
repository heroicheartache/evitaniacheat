@echo off
setlocal
cd /d "%~dp0"

g++ -std=c++17 -O2 -Wall -Wextra ^
  -Iinclude ^
  -Ithird_party/imgui ^
  -Ithird_party/imgui/backends ^
  src/main.cpp ^
  src/memory.cpp ^
  src/game.cpp ^
  src/overlay.cpp ^
  third_party/imgui/imgui.cpp ^
  third_party/imgui/imgui_draw.cpp ^
  third_party/imgui/imgui_tables.cpp ^
  third_party/imgui/imgui_widgets.cpp ^
  third_party/imgui/backends/imgui_impl_win32.cpp ^
  third_party/imgui/backends/imgui_impl_dx11.cpp ^
  -o EvitaniaExternal.exe ^
  -ld3d11 -ld3dcompiler -ldxgi -ldwmapi -lgdi32 -luser32 -lkernel32

if errorlevel 1 exit /b 1
echo Built EvitaniaExternal.exe
