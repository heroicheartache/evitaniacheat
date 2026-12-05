#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include "game.hpp"
#include "memory.hpp"
#include "overlay.hpp"

#include <d3d11.h>
#include <dwmapi.h>
#include <dxgi.h>

#include <chrono>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {
ID3D11Device*           g_pd3dDevice = nullptr;
ID3D11DeviceContext*    g_pd3dDeviceContext = nullptr;
IDXGISwapChain*         g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
bool                    g_swapChainOccluded = false;
UINT                    g_resizeWidth = 0;
UINT                    g_resizeHeight = 0;
RECT                    g_overlayRect{};
bool                    g_menuOpen = true;
bool                    g_clickThroughEnabled = true;

struct GameWindowSearch {
    DWORD pid = 0;
    HWND hwnd = nullptr;
    RECT rect{};
    long long area = 0;
};

void CreateRenderTarget() {
    ID3D11Texture2D* backBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    if (backBuffer) {
        g_pd3dDevice->CreateRenderTargetView(backBuffer, nullptr, &g_mainRenderTargetView);
        backBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel{};
    constexpr D3D_FEATURE_LEVEL kFeatureLevels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        kFeatureLevels, 2, D3D11_SDK_VERSION,
        &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) {
        res = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            kFeatureLevels, 2, D3D11_SDK_VERSION,
            &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    }
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain)        { g_pSwapChain->Release();        g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice)        { g_pd3dDevice->Release();        g_pd3dDevice = nullptr; }
}

void SetClickThrough(HWND hwnd, bool enable) {
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (enable)
        ex |= WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
    else
        ex &= ~(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);

    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    g_clickThroughEnabled = enable;
}

BOOL CALLBACK EnumGameWindow(HWND hwnd, LPARAM lParam) {
    auto* search = reinterpret_cast<GameWindowSearch*>(lParam);
    if (!search || !search->pid)
        return TRUE;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != search->pid || !IsWindowVisible(hwnd))
        return TRUE;

    RECT rect{};
    if (!GetWindowRect(hwnd, &rect))
        return TRUE;

    const long long area = static_cast<long long>(rect.right - rect.left) * (rect.bottom - rect.top);
    if (area < 100 * 100)
        return TRUE;

    if (area > search->area) {
        search->area = area;
        search->rect = rect;
        search->hwnd = hwnd;
    }
    return TRUE;
}

bool FindGameWindowRect(DWORD pid, RECT& out) {
    GameWindowSearch search{};
    search.pid = pid;
    EnumWindows(EnumGameWindow, reinterpret_cast<LPARAM>(&search));
    if (!search.hwnd)
        return false;
    out = search.rect;
    return true;
}

RECT PrimaryMonitorRect() {
    RECT rc{};
    HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (mon && GetMonitorInfoW(mon, &mi)) {
        rc = mi.rcMonitor;
    } else {
        rc.right = GetSystemMetrics(SM_CXSCREEN);
        rc.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    return rc;
}

void UpdateOverlayBounds(HWND hwnd, const GameSnapshot& snapshot) {
    RECT target{};
    if (!snapshot.attached || !FindGameWindowRect(snapshot.pid, target))
        target = PrimaryMonitorRect();

    if (EqualRect(&target, &g_overlayRect))
        return;

    g_overlayRect = target;
    SetWindowPos(
        hwnd, HWND_TOPMOST,
        target.left, target.top,
        target.right - target.left, target.bottom - target.top,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return TRUE;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_resizeWidth = LOWORD(lParam);
        g_resizeHeight = HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xFFF0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
} // namespace

int main() {
    ImGui_ImplWin32_EnableDpiAwareness();
    const float mainScale = ImGui_ImplWin32_GetDpiScaleForMonitor(
        MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));

    WNDCLASSEXW wc{
        sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L,
        GetModuleHandleW(nullptr), nullptr, nullptr, nullptr, nullptr,
        L"EvitaniaExternal", nullptr
    };
    RegisterClassExW(&wc);

    const RECT rc = PrimaryMonitorRect();
    g_overlayRect = rc;
    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        wc.lpszClassName, L"Evitania External",
        WS_POPUP,
        rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) {
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        DestroyWindow(hwnd);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);
    SetClickThrough(hwnd, !g_menuOpen);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.ScaleAllSizes(mainScale);
    style.FontScaleDpi = mainScale;

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    Memory memory;
    GameReader reader(memory);
    GameSnapshot snapshot;
    OverlayUI ui(memory, reader, snapshot, [&](bool open) {
        g_menuOpen = open;
        SetClickThrough(hwnd, !g_menuOpen);
    });

    memory.Attach();
    reader.Refresh(snapshot);

    auto lastRefresh = std::chrono::steady_clock::time_point{};
    bool insertWasDown = false;
    bool done = false;

    while (!done) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        const bool insertDown = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        if (insertDown && !insertWasDown) {
            g_menuOpen = !g_menuOpen;
            SetClickThrough(hwnd, !g_menuOpen);
        }
        insertWasDown = insertDown;

        if (GetAsyncKeyState(VK_END) & 1)
            break;

        if (g_swapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
            Sleep(10);
            continue;
        }
        g_swapChainOccluded = false;

        UpdateOverlayBounds(hwnd, snapshot);
        const auto now = std::chrono::steady_clock::now();
        if (now - lastRefresh >= std::chrono::milliseconds(50)) {
            lastRefresh = now;
            reader.Refresh(snapshot);
        }

        RECT client{};
        GetClientRect(hwnd, &client);
        const UINT width = static_cast<UINT>(client.right - client.left);
        const UINT height = static_cast<UINT>(client.bottom - client.top);
        if (width != g_resizeWidth || height != g_resizeHeight) {
            if (g_resizeWidth && g_resizeHeight) {
                g_resizeWidth = width;
                g_resizeHeight = height;
                CleanupRenderTarget();
                g_pSwapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
                CreateRenderTarget();
            } else {
                g_resizeWidth = width;
                g_resizeHeight = height;
            }
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (g_menuOpen)
            ui.Draw();

        const bool wantClickThrough = !g_menuOpen;
        if (wantClickThrough != g_clickThroughEnabled)
            SetClickThrough(hwnd, wantClickThrough);

        ImGui::Render();
        constexpr float kClear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, kClear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        const HRESULT hr = g_pSwapChain->Present(1, 0);
        g_swapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}
