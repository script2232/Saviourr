#include "overlay.h"
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

Overlay::Overlay() = default;

Overlay::~Overlay() {
    Destroy();
}

bool Overlay::Create(const wchar_t* title, int width, int height) {
    m_width = width;
    m_height = height;

    m_wc = {};
    m_wc.cbSize = sizeof(WNDCLASSEXW);
    m_wc.style = CS_HREDRAW | CS_VREDRAW;
    m_wc.lpfnWndProc = WndProc;
    m_wc.hInstance = GetModuleHandleW(nullptr);
    m_wc.lpszClassName = L"SaviourOverlayClass";
    RegisterClassExW(&m_wc);

    m_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        m_wc.lpszClassName,
        title,
        WS_POPUP,
        0, 0, width, height,
        nullptr, nullptr,
        m_wc.hInstance,
        this
    );

    if (!m_hwnd) return false;

    SetLayeredWindowAttributes(m_hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);

    MARGINS margins = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(m_hwnd, &margins);

    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);

    return true;
}

void Overlay::Destroy() {
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    UnregisterClassW(m_wc.lpszClassName, m_wc.hInstance);
}

bool Overlay::Update() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

void Overlay::SetClickThrough(bool enable) {
    if (!m_hwnd) return;
    LONG exStyle = GetWindowLongW(m_hwnd, GWL_EXSTYLE);
    if (enable)
        exStyle |= WS_EX_TRANSPARENT;
    else
        exStyle &= ~WS_EX_TRANSPARENT;
    SetWindowLongW(m_hwnd, GWL_EXSTYLE, exStyle);
}

void Overlay::SetStreamProof(bool enable) {
    if (!m_hwnd) return;
    m_streamProof = enable;
    SetWindowDisplayAffinity(m_hwnd, enable ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE);
}

HWND Overlay::GetHwnd() const { return m_hwnd; }
int Overlay::GetWidth() const { return m_width; }
int Overlay::GetHeight() const { return m_height; }
bool Overlay::IsMenuOpen() const { return m_menuOpen; }

void Overlay::SetMenuOpen(bool open) {
    m_menuOpen = open;
    SetClickThrough(!open);
}

void Overlay::SyncToWindow(HWND target) {
    if (!target || !m_hwnd) return;
    m_targetHwnd = target;

    RECT rect;
    GetWindowRect(target, &rect);
    int w = rect.right - rect.left;
    int h = rect.bottom - rect.top;

    if (w != m_width || h != m_height) {
        m_width = w;
        m_height = h;
    }

    SetWindowPos(m_hwnd, HWND_TOPMOST, rect.left, rect.top, w, h, SWP_NOACTIVATE);
}

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return TRUE;

    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}
