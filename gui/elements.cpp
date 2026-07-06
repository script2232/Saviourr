#include "elements.h"
#include "theme.h"
#include "../libs/imgui/imgui_internal.h"
#include <Windows.h>
#include <cmath>

std::unordered_map<std::string, AnimatedValue> Elements::g_animations;
AnimatedValue Elements::g_menuAlpha(0.f, 10.f);
AnimatedValue Elements::g_menuScale(0.95f, 12.f);
bool Elements::g_capturingKey = false;
std::string Elements::g_capturingId;

void AnimatedValue::Update(float dt) {
    float diff = target - current;
    if (fabsf(diff) < 0.001f) {
        current = target;
        return;
    }
    current += diff * speed * dt;
}

bool AnimatedValue::IsAnimating() const {
    return fabsf(target - current) > 0.001f;
}

void Elements::UpdateAnimations(float dt) {
    g_menuAlpha.Update(dt);
    g_menuScale.Update(dt);
    for (auto& [key, anim] : g_animations)
        anim.Update(dt);
}

float Elements::GetMenuAlpha() { return g_menuAlpha.current; }

void Elements::SetMenuOpen(bool open) {
    g_menuAlpha.SetTarget(open ? 1.f : 0.f);
    g_menuScale.SetTarget(open ? 1.f : 0.95f);
}

bool Elements::IsMenuAnimating() {
    return g_menuAlpha.IsAnimating() || g_menuScale.IsAnimating();
}

static AnimatedValue& GetAnim(const std::string& id, float initial = 0.f, float speed = 8.f) {
    auto it = Elements::g_animations.find(id);
    if (it == Elements::g_animations.end()) {
        Elements::g_animations[id] = AnimatedValue(initial, speed);
        return Elements::g_animations[id];
    }
    return it->second;
}

static ImU32 LerpColor(ImU32 a, ImU32 b, float t) {
    int ra = (a >> IM_COL32_R_SHIFT) & 0xFF;
    int ga = (a >> IM_COL32_G_SHIFT) & 0xFF;
    int ba = (a >> IM_COL32_B_SHIFT) & 0xFF;
    int aa = (a >> IM_COL32_A_SHIFT) & 0xFF;
    int rb = (b >> IM_COL32_R_SHIFT) & 0xFF;
    int gb = (b >> IM_COL32_G_SHIFT) & 0xFF;
    int bb = (b >> IM_COL32_B_SHIFT) & 0xFF;
    int ab = (b >> IM_COL32_A_SHIFT) & 0xFF;
    return IM_COL32(
        ra + (int)((rb - ra) * t),
        ga + (int)((gb - ga) * t),
        ba + (int)((bb - ba) * t),
        aa + (int)((ab - aa) * t)
    );
}

bool Elements::AnimatedToggle(const char* label, bool* value) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);
    const ImGuiStyle& style = g.Style;

    ImVec2 pos = window->DC.CursorPos;
    float lineHeight = ImGui::GetTextLineHeight();
    float toggleW = 36.f;
    float toggleH = 18.f;
    float circleR = 6.f;
    float totalH = lineHeight + 4.f;

    ImRect bb(pos, ImVec2(pos.x + ImGui::GetContentRegionAvail().x, pos.y + totalH));
    ImGui::ItemSize(bb);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    if (pressed) *value = !(*value);

    std::string animId = std::string("toggle_") + label;
    auto& anim = GetAnim(animId, *value ? 1.f : 0.f, 10.f);
    anim.SetTarget(*value ? 1.f : 0.f);

    float toggleX = pos.x;
    float toggleY = pos.y + (lineHeight - toggleH) * 0.5f;

    ImU32 bgOff = IM_COL32(40, 40, 40, 255);
    ImU32 bgOn = IM_COL32(220, 220, 220, 255);
    ImU32 bg = LerpColor(bgOff, bgOn, anim.current);

    ImDrawList* dl = window->DrawList;
    dl->AddRectFilled(
        ImVec2(toggleX, toggleY),
        ImVec2(toggleX + toggleW, toggleY + toggleH),
        bg, toggleH * 0.5f
    );

    float circleX = toggleX + circleR + 3.f + anim.current * (toggleW - circleR * 2.f - 6.f);
    float circleY = toggleY + toggleH * 0.5f;
    ImU32 circleCol = LerpColor(IM_COL32(120, 120, 120, 255), IM_COL32(20, 20, 20, 255), anim.current);
    dl->AddCircleFilled(ImVec2(circleX, circleY), circleR, circleCol, 24);

    ImU32 textCol = *value ? Theme::COL_TEXT : Theme::COL_TEXT_DIM;
    dl->AddText(ImVec2(toggleX + toggleW + 10.f, pos.y), textCol, label);

    return pressed;
}

bool Elements::AnimatedSliderFloat(const char* label, float* value, float min, float max, const char* fmt) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);
    const ImGuiStyle& style = g.Style;

    ImVec2 pos = window->DC.CursorPos;
    float availW = ImGui::GetContentRegionAvail().x;
    float lineHeight = ImGui::GetTextLineHeight();
    float sliderH = 6.f;
    float totalH = lineHeight + sliderH + 8.f;

    ImRect bb(pos, ImVec2(pos.x + availW, pos.y + totalH));
    ImGui::ItemSize(bb);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    ImRect sliderRect(pos.x, pos.y + lineHeight + 4.f, pos.x + availW, pos.y + lineHeight + 4.f + sliderH);
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

    if (held) {
        float t = (g.IO.MousePos.x - sliderRect.Min.x) / (sliderRect.Max.x - sliderRect.Min.x);
        t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
        *value = min + t * (max - min);
    }

    float normalized = (*value - min) / (max - min);
    normalized = normalized < 0.f ? 0.f : (normalized > 1.f ? 1.f : normalized);

    std::string animId = std::string("slider_") + label;
    auto& anim = GetAnim(animId, normalized, 12.f);
    anim.SetTarget(normalized);

    ImDrawList* dl = window->DrawList;

    ImU32 labelCol = hovered ? Theme::COL_TEXT : Theme::COL_TEXT_DIM;
    char valueStr[64];
    snprintf(valueStr, sizeof(valueStr), fmt, *value);
    dl->AddText(pos, labelCol, label);

    ImVec2 valSize = ImGui::CalcTextSize(valueStr);
    dl->AddText(ImVec2(pos.x + availW - valSize.x, pos.y), Theme::COL_TEXT_DIM, valueStr);

    float sy = pos.y + lineHeight + 4.f;
    dl->AddRectFilled(
        ImVec2(pos.x, sy),
        ImVec2(pos.x + availW, sy + sliderH),
        IM_COL32(30, 30, 30, 255), sliderH * 0.5f
    );

    float fillW = anim.current * availW;
    if (fillW > 1.f) {
        dl->AddRectFilled(
            ImVec2(pos.x, sy),
            ImVec2(pos.x + fillW, sy + sliderH),
            IM_COL32(200, 200, 200, 255), sliderH * 0.5f
        );

        if (hovered) {
            dl->AddRectFilled(
                ImVec2(pos.x, sy),
                ImVec2(pos.x + fillW, sy + sliderH),
                IM_COL32(255, 255, 255, 30), sliderH * 0.5f
            );
        }
    }

    float grabX = pos.x + fillW;
    dl->AddCircleFilled(ImVec2(grabX, sy + sliderH * 0.5f), 5.f, IM_COL32(255, 255, 255, 255), 16);

    return pressed;
}

bool Elements::AnimatedSliderInt(const char* label, int* value, int min, int max) {
    float fval = static_cast<float>(*value);
    bool changed = AnimatedSliderFloat(label, &fval, static_cast<float>(min), static_cast<float>(max), "%.0f");
    *value = static_cast<int>(fval + 0.5f);
    return changed;
}

bool Elements::AnimatedColorEdit(const char* label, float color[4]) {
    ImGui::PushID(label);
    ImVec4 col(color[0], color[1], color[2], color[3]);
    bool changed = ImGui::ColorEdit4("##color", color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
    ImGui::SameLine();
    ImGui::Text("%s", label);
    ImGui::PopID();
    return changed;
}

bool Elements::KeybindButton(const char* label, int* key) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);
    const ImGuiStyle& style = g.Style;

    ImVec2 pos = window->DC.CursorPos;
    float availW = ImGui::GetContentRegionAvail().x;
    float lineHeight = ImGui::GetTextLineHeight();

    char keyName[32] = "None";
    if (*key > 0 && *key < 256) {
        UINT scanCode = MapVirtualKeyA(*key, MAPVK_VK_TO_VSC);
        char name[32] = {};
        if (GetKeyNameTextA(scanCode << 16, name, sizeof(name)) > 0)
            snprintf(keyName, sizeof(keyName), "%s", name);
        else
            snprintf(keyName, sizeof(keyName), "0x%02X", *key);
    }

    std::string btnId = std::string("##key_") + label;
    bool isCapturing = g_capturingKey && g_capturingId == btnId;

    ImU32 labelCol = Theme::COL_TEXT_DIM;
    ImDrawList* dl = window->DrawList;
    dl->AddText(pos, labelCol, label);

    ImGui::SameLine();
    float btnX = pos.x + availW - 80.f;
    ImGui::SetCursorPosX(btnX);

    const char* btnText = isCapturing ? "..." : keyName;
    ImVec4 btnCol = isCapturing ? ImVec4(0.3f, 0.3f, 0.3f, 1.f) : ImVec4(0.1f, 0.1f, 0.1f, 0.8f);
    ImGui::PushStyleColor(ImGuiCol_Button, btnCol);
    bool clicked = ImGui::Button(btnText, ImVec2(80.f, 0));
    ImGui::PopStyleColor();

    if (clicked) {
        if (isCapturing) {
            g_capturingKey = false;
            g_capturingId.clear();
        } else {
            g_capturingKey = true;
            g_capturingId = btnId;
        }
    }

    if (isCapturing) {
        for (int i = 1; i < 256; i++) {
            if (GetAsyncKeyState(i) & 0x8000) {
                if (i == VK_ESCAPE) {
                    *key = 0;
                } else {
                    *key = i;
                }
                g_capturingKey = false;
                g_capturingId.clear();
                break;
            }
        }
    }

    return false;
}

bool Elements::AnimatedTab(const char* label, bool active) {
    std::string animId = std::string("tab_") + label;
    auto& anim = GetAnim(animId, active ? 1.f : 0.f, 10.f);
    anim.SetTarget(active ? 1.f : 0.f);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);
    const ImGuiStyle& style = g.Style;

    ImVec2 textSize = ImGui::CalcTextSize(label);
    ImVec2 pos = window->DC.CursorPos;
    ImVec2 size(textSize.x + 24.f, textSize.y + 12.f);

    ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
    ImGui::ItemSize(bb);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

    ImDrawList* dl = window->DrawList;

    ImU32 textCol = LerpColor(Theme::COL_TEXT_DIM, Theme::COL_TEXT, anim.current);
    ImVec2 textPos(pos.x + (size.x - textSize.x) * 0.5f, pos.y + (size.y - textSize.y) * 0.5f);
    dl->AddText(textPos, textCol, label);

    if (anim.current > 0.01f) {
        float underlineW = textSize.x * anim.current;
        float underlineX = pos.x + (size.x - underlineW) * 0.5f;
        float underlineY = pos.y + size.y - 2.f;
        ImU32 underlineCol = IM_COL32(255, 255, 255, (int)(255 * anim.current));
        dl->AddLine(
            ImVec2(underlineX, underlineY),
            ImVec2(underlineX + underlineW, underlineY),
            underlineCol, 2.f
        );
    }

    if (hovered && !active) {
        dl->AddRectFilled(bb.Min, bb.Max, IM_COL32(255, 255, 255, 8), style.FrameRounding);
    }

    return pressed;
}

bool Elements::AnimatedButton(const char* label, const ImVec2& size) {
    std::string animId = std::string("btn_") + label;
    auto& anim = GetAnim(animId, 0.f, 10.f);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);

    ImVec2 pos = window->DC.CursorPos;
    ImVec2 textSize = ImGui::CalcTextSize(label);
    ImVec2 btnSize = size.x > 0 ? size : ImVec2(textSize.x + 24.f, textSize.y + 10.f);

    ImRect bb(pos, ImVec2(pos.x + btnSize.x, pos.y + btnSize.y));
    ImGui::ItemSize(bb);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

    anim.SetTarget(hovered ? 1.f : 0.f);

    ImDrawList* dl = window->DrawList;
    ImU32 bg = LerpColor(IM_COL32(25, 25, 25, 255), IM_COL32(45, 45, 45, 255), anim.current);
    dl->AddRectFilled(bb.Min, bb.Max, bg, 3.f);
    dl->AddRect(bb.Min, bb.Max, IM_COL32(50, 50, 50, 255), 3.f);

    ImVec2 textPos(pos.x + (btnSize.x - textSize.x) * 0.5f, pos.y + (btnSize.y - textSize.y) * 0.5f);
    dl->AddText(textPos, Theme::COL_TEXT, label);

    return pressed;
}

void Elements::SectionHeader(const char* label) {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1.f));
    ImGui::Text("%s", label);
    ImGui::PopStyleColor();
    ImGui::Spacing();
}

void Elements::Separator() {
    ImGui::Spacing();
    ImGui::SeparatorEx(ImGuiSeparatorFlags_Horizontal, 1.f);
    ImGui::Spacing();
}
