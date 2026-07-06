#pragma once
#include "../libs/imgui/imgui.h"
#include <string>
#include <unordered_map>

class AnimatedValue {
public:
    float current = 0.f;
    float target = 0.f;
    float speed = 8.f;

    AnimatedValue() = default;
    AnimatedValue(float initial, float speed = 8.f) : current(initial), target(initial), speed(speed) {}

    void SetTarget(float t) { target = t; }
    void Update(float dt);
    bool IsAnimating() const;
};

namespace Elements {
    void UpdateAnimations(float dt);

    bool AnimatedToggle(const char* label, bool* value);
    bool AnimatedSliderFloat(const char* label, float* value, float min, float max, const char* fmt = "%.1f");
    bool AnimatedSliderInt(const char* label, int* value, int min, int max);
    bool AnimatedColorEdit(const char* label, float color[4]);
    bool KeybindButton(const char* label, int* key);
    bool AnimatedTab(const char* label, bool active);
    bool AnimatedButton(const char* label, const ImVec2& size = ImVec2(0, 0));

    void SectionHeader(const char* label);
    void Separator();

    float GetMenuAlpha();
    void SetMenuOpen(bool open);
    bool IsMenuAnimating();

    extern std::unordered_map<std::string, AnimatedValue> g_animations;
    extern AnimatedValue g_menuAlpha;
    extern AnimatedValue g_menuScale;
    extern bool g_capturingKey;
    extern std::string g_capturingId;
}
