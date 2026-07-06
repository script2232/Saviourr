#include "menu.h"
#include "elements.h"
#include "theme.h"

int Menu::g_activeTab = 0;

static void RenderCombatTab(FeatureSettings& s) {
    Elements::SectionHeader("AIMBOT");
    Elements::AnimatedToggle("Enable Aimbot", &s.aimbotEnabled);
    Elements::AnimatedSliderFloat("FOV", &s.aimbotFOV, 10.f, 500.f, "%.0f");
    Elements::AnimatedSliderFloat("Smoothing", &s.aimbotSmoothing, 1.f, 20.f, "%.1f");
    Elements::AnimatedToggle("Prediction", &s.aimbotPrediction);
    if (s.aimbotPrediction)
        Elements::AnimatedSliderFloat("Bullet Speed", &s.predictionBulletSpeed, 100.f, 5000.f, "%.0f");
    Elements::AnimatedToggle("Team Check", &s.teamCheck);
    Elements::AnimatedToggle("Knock Check", &s.knockCheck);
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Right Mouse Button");
    Elements::KeybindButton("Aim Key", &s.aimbotKey);

    Elements::Separator();
    Elements::SectionHeader("TRIGGERBOT");
    Elements::AnimatedToggle("Enable Triggerbot", &s.triggerbotEnabled);
    Elements::AnimatedSliderFloat("Fire Delay (ms)", &s.triggerbotDelay, 0.f, 500.f, "%.0f");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when enabled");
    Elements::KeybindButton("Trigger Key", &s.triggerbotKey);
}

static void RenderVisualsTab(FeatureSettings& s) {
    Elements::SectionHeader("ESP");
    Elements::AnimatedToggle("Enable ESP", &s.espEnabled);
    if (s.espEnabled) {
        Elements::AnimatedToggle("2D Boxes", &s.espBoxes);
        Elements::AnimatedToggle("3D Boxes", &s.espBoxes3D);
        Elements::AnimatedToggle("Health Bars", &s.espHealthBars);
        Elements::AnimatedToggle("Names", &s.espNames);
        Elements::AnimatedToggle("Distance", &s.espDistance);
        Elements::AnimatedToggle("Skeleton", &s.espSkeleton);
        Elements::AnimatedToggle("ESP Preview", &s.espPreview);

        Elements::Separator();
        Elements::SectionHeader("ESP COLORS");
        Elements::AnimatedColorEdit("Box Color", s.espBoxColor);
        Elements::AnimatedColorEdit("Skeleton Color", s.espSkeletonColor);
        Elements::AnimatedColorEdit("Name Color", s.espNameColor);
        Elements::AnimatedColorEdit("Health Color", s.espHealthColor);
        Elements::AnimatedColorEdit("Distance Color", s.espDistanceColor);
    }
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("ESP Key", &s.espKey);

    Elements::Separator();
    Elements::SectionHeader("CHAMS");
    Elements::AnimatedToggle("Enable Chams", &s.chamsEnabled);
    if (s.chamsEnabled)
        Elements::AnimatedColorEdit("Chams Color", s.chamsColor);
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Chams Key", &s.chamsKey);

    Elements::Separator();
    Elements::SectionHeader("TRAIL");
    Elements::AnimatedToggle("Enable Trail", &s.trailEnabled);
    if (s.trailEnabled)
        Elements::AnimatedColorEdit("Trail Color", s.trailColor);
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Trail Key", &s.trailKey);

    Elements::Separator();
    Elements::SectionHeader("VISUAL FOOTSTEPS");
    Elements::AnimatedToggle("Enable Footsteps", &s.footstepsEnabled);
    if (s.footstepsEnabled)
        Elements::AnimatedColorEdit("Footstep Color", s.footstepsColor);
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Footsteps Key", &s.footstepsKey);

    Elements::Separator();
    Elements::SectionHeader("ENVIRONMENT");
    Elements::AnimatedToggle("Fog Changer", &s.fogChangerEnabled);
    if (s.fogChangerEnabled) {
        Elements::AnimatedSliderFloat("Fog Start", &s.fogStart, 0.f, 10000.f, "%.0f");
        Elements::AnimatedSliderFloat("Fog End", &s.fogEnd, 100.f, 100000.f, "%.0f");
        Elements::AnimatedColorEdit("Fog Color", s.fogColor);
    }
    Elements::AnimatedToggle("Time Changer", &s.timeChangerEnabled);
    if (s.timeChangerEnabled)
        Elements::AnimatedSliderFloat("Clock Time", &s.clockTime, 0.f, 24.f, "%.1f");
}

static void RenderMovementTab(FeatureSettings& s) {
    Elements::SectionHeader("FLY");
    Elements::AnimatedToggle("Enable Fly", &s.flyEnabled);
    if (s.flyEnabled)
        Elements::AnimatedSliderFloat("Fly Speed", &s.flySpeed, 10.f, 500.f, "%.0f");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Fly Key", &s.flyKey);

    Elements::Separator();
    Elements::SectionHeader("SPEED");
    Elements::AnimatedToggle("Enable Speed", &s.speedEnabled);
    if (s.speedEnabled)
        Elements::AnimatedSliderFloat("Walk Speed", &s.speedValue, 16.f, 500.f, "%.0f");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Speed Key", &s.speedKey);

    Elements::Separator();
    Elements::SectionHeader("JUMP");
    Elements::AnimatedToggle("Enable Jump Modifier", &s.jumpEnabled);
    if (s.jumpEnabled)
        Elements::AnimatedSliderFloat("Jump Power", &s.jumpValue, 10.f, 300.f, "%.0f");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Jump Key", &s.jumpKey);

    Elements::Separator();
    Elements::SectionHeader("NOCLIP");
    Elements::AnimatedToggle("Enable Noclip", &s.noclipEnabled);
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: Always active when toggled");
    Elements::KeybindButton("Noclip Key", &s.noclipKey);

    Elements::Separator();
    Elements::SectionHeader("TELEPORT");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Teleports to nearest enemy");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Default: No key set");
    Elements::KeybindButton("Teleport Key", &s.teleportKey);
}

static void RenderMiscTab(FeatureSettings& s) {
    Elements::SectionHeader("DISPLAY");
    Elements::AnimatedToggle("V-Sync", &s.vsync);
    Elements::AnimatedToggle("Stream Proof", &s.streamProof);

    Elements::Separator();
    Elements::SectionHeader("HOTKEYS");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "INSERT - Toggle Menu");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "END - Close Saviour");
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Bind individual features in their tabs");
}

static void RenderConfigsTab(FeatureSettings& s) {
    Elements::SectionHeader("CONFIGURATION");
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "Profiles saved to %%APPDATA%%/Saviour/configs/");
    ImGui::Spacing();

    static char profileName[64] = "default";
    ImGui::SetNextItemWidth(200.f);
    ImGui::InputText("Profile Name", profileName, sizeof(profileName));
    ImGui::Spacing();

    if (Elements::AnimatedButton("Save Profile", ImVec2(120.f, 28.f))) {
        extern void SaveConfig(const char* name, const FeatureSettings& settings);
        SaveConfig(profileName, s);
    }
    ImGui::SameLine();
    if (Elements::AnimatedButton("Load Profile", ImVec2(120.f, 28.f))) {
        extern void LoadConfig(const char* name, FeatureSettings& settings);
        LoadConfig(profileName, s);
    }
    ImGui::SameLine();
    if (Elements::AnimatedButton("Delete Profile", ImVec2(120.f, 28.f))) {
        extern void DeleteConfig(const char* name);
        DeleteConfig(profileName);
    }
}

void Menu::Render(FeatureSettings& settings) {
    float alpha = Elements::GetMenuAlpha();
    if (alpha < 0.01f) return;

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 40));

    float scale = 0.95f + 0.05f * (alpha);
    ImVec2 menuSize(520.f * scale, 420.f * scale);

    ImGui::SetNextWindowSize(menuSize, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(
        ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f),
        ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f)
    );

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoScrollbar;

    ImGui::Begin("##SaviourMenu", nullptr, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();

    ImVec2 titleCenter(wp.x + ws.x * 0.5f, wp.y + 20.f);
    const char* title = "Saviour";
    ImVec2 titleSize = ImGui::CalcTextSize(title);
    dl->AddText(
        ImVec2(titleCenter.x - titleSize.x * 0.5f, titleCenter.y - titleSize.y * 0.5f),
        Theme::COL_TEXT, title
    );

    float tabBarY = wp.y + 42.f;
    float tabBarX = wp.x + 12.f;
    ImGui::SetCursorScreenPos(ImVec2(tabBarX, tabBarY));

    const char* tabs[] = { "Combat", "Visuals", "Movement", "Misc", "Configs" };
    int tabCount = 5;

    ImGui::BeginGroup();
    for (int i = 0; i < tabCount; i++) {
        if (i > 0) ImGui::SameLine();
        if (Elements::AnimatedTab(tabs[i], g_activeTab == i))
            g_activeTab = i;
    }
    ImGui::EndGroup();

    float contentY = tabBarY + 36.f;
    ImGui::SetCursorScreenPos(ImVec2(wp.x + 12.f, contentY));

    ImGui::BeginChild("##content", ImVec2(ws.x - 24.f, ws.y - contentY + wp.y - 12.f), false, ImGuiWindowFlags_NoScrollbar);

    switch (g_activeTab) {
    case 0: RenderCombatTab(settings); break;
    case 1: RenderVisualsTab(settings); break;
    case 2: RenderMovementTab(settings); break;
    case 3: RenderMiscTab(settings); break;
    case 4: RenderConfigsTab(settings); break;
    }

    ImGui::EndChild();
    ImGui::End();
    ImGui::PopStyleVar(2);
}
