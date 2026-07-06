#pragma once
#include <Windows.h>
#include <dwmapi.h>

class Overlay {
public:
    Overlay();
    ~Overlay();

    bool Create(const wchar_t* title, int width, int height);
    void Destroy();

    bool Update();
    void SetClickThrough(bool enable);
    void SetStreamProof(bool enable);

    HWND GetHwnd() const;
    int GetWidth() const;
    int GetHeight() const;
    bool IsMenuOpen() const;
    void SetMenuOpen(bool open);

    void SyncToWindow(HWND target);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    HWND m_hwnd = nullptr;
    HWND m_targetHwnd = nullptr;
    int m_width = 0;
    int m_height = 0;
    bool m_menuOpen = false;
    bool m_streamProof = false;

    WNDCLASSEXW m_wc{};
};
