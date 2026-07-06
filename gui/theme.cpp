#include "theme.h"

ImFont* Theme::g_font = nullptr;
ImFont* Theme::g_fontBold = nullptr;
ImFont* Theme::g_fontSmall = nullptr;

void Theme::Apply() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(12, 12);
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 6);
    style.ItemInnerSpacing = ImVec2(6, 4);
    style.IndentSpacing = 16.f;
    style.ScrollbarSize = 10.f;
    style.GrabMinSize = 8.f;

    style.WindowBorderSize = 1.f;
    style.ChildBorderSize = 1.f;
    style.FrameBorderSize = 0.f;
    style.PopupBorderSize = 1.f;

    style.WindowRounding = 6.f;
    style.ChildRounding = 4.f;
    style.FrameRounding = 3.f;
    style.PopupRounding = 4.f;
    style.ScrollbarRounding = 3.f;
    style.GrabRounding = 2.f;
    style.TabRounding = 3.f;

    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ImVec4(1.f, 1.f, 1.f, 1.f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.31f, 0.31f, 0.31f, 1.f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.04f, 0.04f, 0.04f, 0.98f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.07f, 0.07f, 0.07f, 0.6f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.06f, 0.06f, 0.06f, 0.98f);
    colors[ImGuiCol_Border] = ImVec4(0.18f, 0.18f, 0.18f, 0.6f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.f, 0.f, 0.f, 0.f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.1f, 0.1f, 0.1f, 0.8f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.16f, 0.16f, 0.8f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.2f, 0.2f, 0.2f, 0.8f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.04f, 0.04f, 0.04f, 1.f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.07f, 0.07f, 0.07f, 1.f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.04f, 0.04f, 0.04f, 0.75f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.07f, 0.07f, 0.07f, 1.f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.04f, 0.04f, 0.04f, 0.6f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.2f, 0.2f, 0.2f, 1.f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.f, 1.f, 1.f, 1.f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.8f, 0.8f, 0.8f, 1.f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.f, 1.f, 1.f, 1.f);
    colors[ImGuiCol_Button] = ImVec4(0.1f, 0.1f, 0.1f, 0.8f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.16f, 0.16f, 0.16f, 0.8f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.2f, 0.2f, 0.2f, 0.8f);
    colors[ImGuiCol_Header] = ImVec4(0.12f, 0.12f, 0.12f, 0.8f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.16f, 0.16f, 0.16f, 0.8f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.2f, 0.2f, 0.2f, 0.8f);
    colors[ImGuiCol_Separator] = ImVec4(0.14f, 0.14f, 0.14f, 0.6f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(0.2f, 0.2f, 0.2f, 0.5f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.4f, 0.4f, 0.4f, 0.7f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(0.5f, 0.5f, 0.5f, 0.9f);
    colors[ImGuiCol_Tab] = ImVec4(0.08f, 0.08f, 0.08f, 1.f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.16f, 0.16f, 0.16f, 1.f);
    colors[ImGuiCol_TabActive] = ImVec4(0.12f, 0.12f, 0.12f, 1.f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.06f, 0.06f, 0.06f, 1.f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.1f, 0.1f, 0.1f, 1.f);

    ImGuiIO& io = ImGui::GetIO();
    g_font = io.Fonts->AddFontDefault();
    g_fontBold = io.Fonts->AddFontDefault();
    g_fontSmall = io.Fonts->AddFontDefault();
}

void Theme::PushFont() {
    if (g_font) ImGui::PushFont(g_font);
}

void Theme::PopFont() {
    ImGui::PopFont();
}
