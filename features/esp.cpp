#include "esp.h"
#include "../gui/theme.h"
#include "../libs/imgui/imgui.h"
#include <cmath>
#include <algorithm>

static ImU32 Float4ToU32(const float c[4]) {
    return IM_COL32(
        (int)(c[0] * 255.f),
        (int)(c[1] * 255.f),
        (int)(c[2] * 255.f),
        (int)(c[3] * 255.f)
    );
}

static bool GetBoundingBox2D(const PlayerData& p, const Roblox& roblox,
    Vec2& topLeft, Vec2& bottomRight) {
    Vec3 halfSize = p.size * 0.5f;
    Vec3 corners[8] = {
        { p.position.x - halfSize.x, p.position.y - halfSize.y, p.position.z - halfSize.z },
        { p.position.x + halfSize.x, p.position.y - halfSize.y, p.position.z - halfSize.z },
        { p.position.x + halfSize.x, p.position.y + halfSize.y, p.position.z - halfSize.z },
        { p.position.x - halfSize.x, p.position.y + halfSize.y, p.position.z - halfSize.z },
        { p.position.x - halfSize.x, p.position.y - halfSize.y, p.position.z + halfSize.z },
        { p.position.x + halfSize.x, p.position.y - halfSize.y, p.position.z + halfSize.z },
        { p.position.x + halfSize.x, p.position.y + halfSize.y, p.position.z + halfSize.z },
        { p.position.x - halfSize.x, p.position.y + halfSize.y, p.position.z + halfSize.z },
    };

    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    bool anyVisible = false;

    for (int i = 0; i < 8; i++) {
        auto w2s = roblox.WorldToScreen(corners[i]);
        if (w2s.visible) anyVisible = true;
        if (w2s.screen.x < minX) minX = w2s.screen.x;
        if (w2s.screen.y < minY) minY = w2s.screen.y;
        if (w2s.screen.x > maxX) maxX = w2s.screen.x;
        if (w2s.screen.y > maxY) maxY = w2s.screen.y;
    }

    if (!anyVisible) return false;

    topLeft = { minX, minY };
    bottomRight = { maxX, maxY };
    return true;
}

static void DrawBox2D(ImDrawList* dl, const Vec2& tl, const Vec2& br, ImU32 color) {
    float thickness = 1.5f;
    dl->AddRect(
        ImVec2(tl.x, tl.y),
        ImVec2(br.x, br.y),
        color, 0.f, 0, thickness
    );
    dl->AddRect(
        ImVec2(tl.x - 1.f, tl.y - 1.f),
        ImVec2(br.x + 1.f, br.y + 1.f),
        IM_COL32(0, 0, 0, 180), 0.f, 0, 1.f
    );
}

static void DrawBox3D(const PlayerData& p, const Roblox& roblox, ImDrawList* dl, ImU32 color) {
    Vec3 hs = p.size * 0.5f;
    Vec3 c[8] = {
        { p.position.x - hs.x, p.position.y - hs.y, p.position.z - hs.z },
        { p.position.x + hs.x, p.position.y - hs.y, p.position.z - hs.z },
        { p.position.x + hs.x, p.position.y + hs.y, p.position.z - hs.z },
        { p.position.x - hs.x, p.position.y + hs.y, p.position.z - hs.z },
        { p.position.x - hs.x, p.position.y - hs.y, p.position.z + hs.z },
        { p.position.x + hs.x, p.position.y - hs.y, p.position.z + hs.z },
        { p.position.x + hs.x, p.position.y + hs.y, p.position.z + hs.z },
        { p.position.x - hs.x, p.position.y + hs.y, p.position.z + hs.z },
    };

    Vec2 s[8];
    for (int i = 0; i < 8; i++) {
        auto w2s = roblox.WorldToScreen(c[i]);
        s[i] = w2s.screen;
    }

    int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4},
        {0,4},{1,5},{2,6},{3,7}
    };

    for (auto& e : edges) {
        dl->AddLine(
            ImVec2(s[e[0]].x, s[e[0]].y),
            ImVec2(s[e[1]].x, s[e[1]].y),
            color, 1.5f
        );
    }
}

static void DrawHealthBar(ImDrawList* dl, const Vec2& tl, const Vec2& br, float health, float maxHealth, ImU32 color) {
    float barWidth = 4.f;
    float barX = tl.x - barWidth - 3.f;
    float ratio = maxHealth > 0.f ? Math::Clamp(health / maxHealth, 0.f, 1.f) : 0.f;
    float barH = (br.y - tl.y) * ratio;

    dl->AddRectFilled(
        ImVec2(barX, tl.y),
        ImVec2(barX + barWidth, br.y),
        IM_COL32(0, 0, 0, 180), 0.f
    );

    ImU32 healthCol;
    if (ratio > 0.6f)
        healthCol = IM_COL32(80, 255, 80, 255);
    else if (ratio > 0.3f)
        healthCol = IM_COL32(255, 200, 50, 255);
    else
        healthCol = IM_COL32(255, 60, 60, 255);

    dl->AddRectFilled(
        ImVec2(barX, br.y - barH),
        ImVec2(barX + barWidth, br.y),
        healthCol, 0.f
    );
}

static void DrawSkeleton(const PlayerData& p, const Roblox& roblox, ImDrawList* dl, ImU32 color, RigType rig) {
    auto projectBone = [&](int idx) -> Vec2 {
        if (idx < 0 || idx >= 20 || !p.bones[idx].valid) return { -1.f, -1.f };
        auto w2s = roblox.WorldToScreen(p.bones[idx].position);
        return w2s.screen;
    };

    auto drawBone = [&](int a, int b) {
        Vec2 sa = projectBone(a);
        Vec2 sb = projectBone(b);
        if (sa.x < 0 || sb.x < 0) return;
        dl->AddLine(
            ImVec2(sa.x, sa.y),
            ImVec2(sb.x, sb.y),
            color, 2.f
        );
    };

    if (rig == RigType::R6) {
        drawBone(0, 1);
        drawBone(1, 2);
        drawBone(1, 3);
        drawBone(1, 4);
        drawBone(1, 5);
    } else if (rig == RigType::R15) {
        drawBone(0, 1);
        drawBone(1, 2);
        drawBone(1, 3);
        drawBone(3, 4);
        drawBone(4, 5);
        drawBone(1, 6);
        drawBone(6, 7);
        drawBone(7, 8);
        drawBone(2, 9);
        drawBone(9, 10);
        drawBone(10, 11);
        drawBone(2, 12);
        drawBone(12, 13);
        drawBone(13, 14);
    }
}

void ESP::Render(const Roblox& roblox, const FeatureSettings& settings) {
    if (!settings.espEnabled) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 boxCol = Float4ToU32(settings.espBoxColor);
    ImU32 skelCol = Float4ToU32(settings.espSkeletonColor);
    ImU32 nameCol = Float4ToU32(settings.espNameColor);
    ImU32 distCol = Float4ToU32(settings.espDistanceColor);

    const auto* local = roblox.GetLocalPlayerData();

    for (const auto& player : roblox.GetPlayers()) {
        if (!player.isAlive) continue;
        if (player.isLocalPlayer) continue;

        if (settings.teamCheck && local && player.team == local->team && local->team != 0)
            continue;
        if (settings.knockCheck && player.health <= 0.f)
            continue;

        Vec2 tl, br;
        bool hasBox = GetBoundingBox2D(player, roblox, tl, br);

        if (settings.espBoxes && hasBox)
            DrawBox2D(dl, tl, br, boxCol);

        if (settings.espBoxes3D)
            DrawBox3D(player, roblox, dl, boxCol);

        if (settings.espHealthBars && hasBox)
            DrawHealthBar(dl, tl, br, player.health, player.maxHealth, 0);

        if (settings.espNames) {
            auto headW2S = roblox.WorldToScreen(player.headPosition + Vec3{ 0.f, 1.f, 0.f });
            dl->AddText(
                ImVec2(headW2S.screen.x - ImGui::CalcTextSize(player.displayName.c_str()).x * 0.5f, headW2S.screen.y),
                nameCol, player.displayName.c_str()
            );
        }

        if (settings.espDistance && local && hasBox) {
            float dist = player.position.DistanceTo(local->position);
            char buf[32];
            snprintf(buf, sizeof(buf), "%.0fm", dist);
            dl->AddText(
                ImVec2((tl.x + br.x) * 0.5f - ImGui::CalcTextSize(buf).x * 0.5f, br.y + 2.f),
                distCol, buf
            );
        }

        if (settings.espSkeleton)
            DrawSkeleton(player, roblox, dl, skelCol, player.rigType);
    }
}

void ESP::RenderPreview(const FeatureSettings& settings) {
    if (!settings.espPreview) return;

    ImVec2 previewPos(20.f, ImGui::GetIO().DisplaySize.y - 180.f);
    ImVec2 previewSize(120.f, 160.f);

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    dl->AddRectFilled(previewPos, ImVec2(previewPos.x + previewSize.x, previewPos.y + previewSize.y),
        IM_COL32(10, 10, 10, 200), 4.f);
    dl->AddRect(previewPos, ImVec2(previewPos.x + previewSize.x, previewPos.y + previewSize.y),
        IM_COL32(40, 40, 40, 255), 4.f);

    float cx = previewPos.x + previewSize.x * 0.5f;
    float top = previewPos.y + 15.f;
    float bot = previewPos.y + previewSize.y - 15.f;
    float halfW = 25.f;

    ImU32 boxCol = Float4ToU32(settings.espBoxColor);
    ImU32 skelCol = Float4ToU32(settings.espSkeletonColor);

    if (settings.espBoxes) {
        dl->AddRect(
            ImVec2(cx - halfW, top),
            ImVec2(cx + halfW, bot),
            boxCol, 0.f, 0, 1.5f
        );
    }

    if (settings.espSkeleton) {
        float headY = top + 10.f;
        float shoulderY = top + 30.f;
        float hipY = bot - 40.f;
        float footY = bot - 5.f;

        dl->AddCircleFilled(ImVec2(cx, headY), 5.f, skelCol, 12);
        dl->AddLine(ImVec2(cx, headY + 5.f), ImVec2(cx, hipY), skelCol, 2.f);
        dl->AddLine(ImVec2(cx - 20.f, shoulderY), ImVec2(cx + 20.f, shoulderY), skelCol, 2.f);
        dl->AddLine(ImVec2(cx, hipY), ImVec2(cx - 15.f, footY), skelCol, 2.f);
        dl->AddLine(ImVec2(cx, hipY), ImVec2(cx + 15.f, footY), skelCol, 2.f);
    }

    if (settings.espHealthBars) {
        float barX = cx - halfW - 6.f;
        dl->AddRectFilled(ImVec2(barX, top), ImVec2(barX + 4.f, bot), IM_COL32(0, 0, 0, 180));
        dl->AddRectFilled(ImVec2(barX, top + (bot - top) * 0.2f), ImVec2(barX + 4.f, bot), IM_COL32(80, 255, 80, 255));
    }

    if (settings.espNames) {
        ImU32 nameCol = Float4ToU32(settings.espNameColor);
        const char* preview = "Preview";
        ImVec2 ts = ImGui::CalcTextSize(preview);
        dl->AddText(ImVec2(cx - ts.x * 0.5f, top - 14.f), nameCol, preview);
    }
}
