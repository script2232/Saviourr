#include <Windows.h>
#include <cstdio>
#include <chrono>

#include "overlay/overlay.h"
#include "overlay/renderer.h"
#include "memory/memory.h"
#include "memory/roblox.h"
#include "gui/theme.h"
#include "gui/elements.h"
#include "gui/menu.h"
#include "features/esp.h"
#include "features/aimbot.h"
#include "features/movement.h"
#include "features/visuals.h"
#include "features/misc.h"
#include "utils/config.h"
#include "libs/imgui/imgui.h"

static FeatureSettings g_settings;
static bool g_running = true;
static bool g_menuOpen = false;

static void HandleHotkeys() {
    static bool insertWasDown = false;
    bool insertDown = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
    if (insertDown && !insertWasDown) {
        g_menuOpen = !g_menuOpen;
        Elements::SetMenuOpen(g_menuOpen);
    }
    insertWasDown = insertDown;

    static bool endWasDown = false;
    bool endDown = (GetAsyncKeyState(VK_END) & 0x8000) != 0;
    if (endDown && !endWasDown) {
        g_running = false;
    }
    endWasDown = endDown;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    AllocConsole();
    FILE* conout;
    freopen_s(&conout, "CONOUT$", "w", stdout);
    printf("[Saviour] Starting... BUILD 2026-07-06-SCAN-V3\n");
    printf("[Saviour] If you see this line, the new build is running.\n");

    Memory mem;
    printf("[Saviour] Waiting for RobloxPlayerBeta.exe...\n");

    while (!mem.Attach(L"RobloxPlayerBeta.exe")) {
        if (GetAsyncKeyState(VK_END) & 0x8000) {
            printf("[Saviour] Aborted.\n");
            return 0;
        }
        Sleep(500);
    }
    printf("[Saviour] Attached to PID %lu\n", mem.GetProcessId());

    Roblox roblox;
    int retryCount = 0;
    while (!roblox.Init(&mem)) {
        retryCount++;
        if (retryCount > 20) {
            printf("[Saviour] Failed to initialize game data. Offsets may be outdated.\n");
            Sleep(3000);
            return 1;
        }
        Sleep(500);
    }
    printf("[Saviour] Game data initialized\n");

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);

    Overlay overlay;
    if (!overlay.Create(L"Saviour", screenW, screenH)) {
        printf("[Saviour] Failed to create overlay window\n");
        return 1;
    }
    printf("[Saviour] Overlay created\n");

    Renderer renderer;
    if (!renderer.Init(&overlay)) {
        printf("[Saviour] Failed to initialize renderer\n");
        return 1;
    }
    printf("[Saviour] Renderer initialized\n");

    Theme::Apply();
    printf("[Saviour] Theme applied\n");

    Config::Load("default", g_settings);
    printf("[Saviour] Config loaded\n");

    using Clock = std::chrono::high_resolution_clock;
    auto lastFrame = Clock::now();
    float gameTime = 0.f;

    printf("[Saviour] Running. INSERT=menu, END=exit\n");

    int frameCount = 0;
    while (g_running) {
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - lastFrame).count();
        lastFrame = now;
        gameTime += dt;

        if (!overlay.Update()) break;

        HandleHotkeys();

        overlay.SetMenuOpen(g_menuOpen);

        HWND robloxHwnd = FindWindowA(nullptr, "Roblox");
        if (robloxHwnd)
            overlay.SyncToWindow(robloxHwnd);

        if (!mem.IsAttached()) {
            if (!mem.Attach(L"RobloxPlayerBeta.exe")) {
                Sleep(100);
                continue;
            }
            roblox.Init(&mem);
        }

        roblox.Update();

        if (frameCount % 60 == 0) {
            roblox.DebugLog();
        }
        frameCount++;

        Elements::UpdateAnimations(dt);

        Aimbot::Run(roblox, g_settings);
        Aimbot::RunTriggerbot(roblox, g_settings);
        Movement::Run(roblox, g_settings);
        Visuals::ApplyEnvironment(roblox, g_settings);
        Misc::Apply(overlay, g_settings);

        renderer.BeginFrame();

        ESP::Render(roblox, g_settings);
        ESP::RenderPreview(g_settings);
        Aimbot::RenderFOV(g_settings);
        Visuals::RenderChams(roblox, g_settings);
        Visuals::RenderTrails(roblox, g_settings, gameTime);
        Visuals::RenderFootsteps(roblox, g_settings, gameTime);

        if (g_menuOpen || Elements::IsMenuAnimating()) {
            Menu::Render(g_settings);
        }

        renderer.EndFrame();
        renderer.Present(g_settings.vsync);
    }

    printf("[Saviour] Shutting down...\n");
    Config::Save("default", g_settings);

    renderer.Shutdown();
    overlay.Destroy();
    mem.Detach();

    if (conout) fclose(conout);
    FreeConsole();

    return 0;
}
