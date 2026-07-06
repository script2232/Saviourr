#pragma once
#include <d3d11.h>
#include <dxgi.h>
#include "../overlay/overlay.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
struct IDXGISwapChain;

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool Init(Overlay* overlay);
    void Shutdown();

    void BeginFrame();
    void EndFrame();
    void Present(bool vsync);

    void Resize(int width, int height);

    ID3D11Device* GetDevice() const;
    ID3D11DeviceContext* GetContext() const;
    ID3D11RenderTargetView* GetRenderTarget() const;

private:
    bool CreateDeviceAndSwapChain(HWND hwnd, int width, int height);
    bool CreateRenderTarget();
    void CleanupRenderTarget();

    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swapChain = nullptr;
    ID3D11RenderTargetView* m_renderTarget = nullptr;

    Overlay* m_overlay = nullptr;
    bool m_initialized = false;
};
