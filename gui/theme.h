#pragma once
#include "../libs/imgui/imgui.h"

namespace Theme {
    constexpr ImU32 COL_BG = IM_COL32(10, 10, 10, 255);
    constexpr ImU32 COL_BG_SECONDARY = IM_COL32(18, 18, 18, 255);
    constexpr ImU32 COL_BG_TERTIARY = IM_COL32(25, 25, 25, 255);
    constexpr ImU32 COL_TEXT = IM_COL32(255, 255, 255, 255);
    constexpr ImU32 COL_TEXT_DIM = IM_COL32(160, 160, 160, 255);
    constexpr ImU32 COL_TEXT_DISABLED = IM_COL32(80, 80, 80, 255);
    constexpr ImU32 COL_ACCENT = IM_COL32(255, 255, 255, 255);
    constexpr ImU32 COL_ACCENT_DIM = IM_COL32(200, 200, 200, 255);
    constexpr ImU32 COL_HOVER = IM_COL32(40, 40, 40, 255);
    constexpr ImU32 COL_ACTIVE = IM_COL32(50, 50, 50, 255);
    constexpr ImU32 COL_BORDER = IM_COL32(45, 45, 45, 255);
    constexpr ImU32 COL_SEPARATOR = IM_COL32(35, 35, 35, 255);
    constexpr ImU32 COL_HEALTH_FULL = IM_COL32(80, 255, 80, 255);
    constexpr ImU32 COL_HEALTH_EMPTY = IM_COL32(255, 60, 60, 255);

    void Apply();
    void PushFont();
    void PopFont();

    extern ImFont* g_font;
    extern ImFont* g_fontBold;
    extern ImFont* g_fontSmall;
}
