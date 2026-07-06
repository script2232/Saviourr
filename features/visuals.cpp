#include "visuals.h"
#include "../libs/imgui/imgui.h"
#include "../gui/theme.h"
#include <cmath>
#include <algorithm>

static std::vector<std::deque<TrailPoint>> g_trails;
static std::vector<FootstepPoint> g_footsteps;
static Vec3 g_lastLocalPos = {};

static ImU32 Float4ToU32(const float c[4]) {
    return IM_COL32(
        (int)(c[0] * 255.f),
        (int)(c[1] * 255.f),
        (int)(c[2] * 255.f),
        (int)(c[3] * 255.f)
    );
}

void Visuals::RenderChams(const Roblox& roblox, const FeatureSettings& settings) {
    if (!settings.chamsEnabled) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 chamCol = Float4ToU32(settings.chamsColor);

    const auto* local = roblox.GetLocalPlayerData();

    for (const auto& player : roblox.GetPlayers()) {
        if (!player.isAlive || player.isLocalPlayer) continue;
        if (settings.teamCheck && local && player.team == local->team && local->team != 0) continue;

        for (int i = 0; i < 20; i++) {
            if (!player.bones[i].valid) continue;
            auto w2s = roblox.WorldToScreen(player.bones[i].position);
            dl->AddCircleFilled(ImVec2(w2s.screen.x, w2s.screen.y), 3.f, chamCol, 8);
        }

        Vec3 hs = player.size * 0.5f;
        Vec3 top = player.position + Vec3{ 0.f, hs.y, 0.f };
        Vec3 bot = player.position - Vec3{ 0.f, hs.y, 0.f };

        auto w2sTop = roblox.WorldToScreen(top);
        auto w2sBot = roblox.WorldToScreen(bot);

        float height = w2sBot.screen.y - w2sTop.screen.y;
        float width = height * 0.4f;

        ImU32 fillCol = IM_COL32(
            (int)(settings.chamsColor[0] * 255.f),
            (int)(settings.chamsColor[1] * 255.f),
            (int)(settings.chamsColor[2] * 255.f),
            (int)(settings.chamsColor[3] * 80.f)
        );

        dl->AddRectFilled(
            ImVec2(w2sTop.screen.x - width * 0.5f, w2sTop.screen.y),
            ImVec2(w2sTop.screen.x + width * 0.5f, w2sBot.screen.y),
            fillCol, 2.f
        );
    }
}

void Visuals::RenderTrails(const Roblox& roblox, FeatureSettings& settings, float currentTime) {
    if (!settings.trailEnabled) {
        g_trails.clear();
        return;
    }

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 trailCol = Float4ToU32(settings.trailColor);

    const auto& players = roblox.GetPlayers();

    while (g_trails.size() < players.size())
        g_trails.push_back({});

    for (size_t i = 0; i < players.size(); i++) {
        const auto& player = players[i];
        if (!player.isAlive || player.isLocalPlayer) continue;

        if (g_trails[i].empty() ||
            g_trails[i].back().position.DistanceTo(player.position) > 0.5f) {
            g_trails[i].push_back({ player.position, currentTime });
        }

        while (!g_trails[i].empty() && currentTime - g_trails[i].front().time > 3.f)
            g_trails[i].pop_front();

        if (g_trails[i].size() < 2) continue;

        for (size_t j = 1; j < g_trails[i].size(); j++) {
            auto w2sA = roblox.WorldToScreen(g_trails[i][j - 1].position);
            auto w2sB = roblox.WorldToScreen(g_trails[i][j].position);

            float age = currentTime - g_trails[i][j].time;
            float alpha = 1.f - (age / 3.f);
            alpha = alpha < 0.f ? 0.f : (alpha > 1.f ? 1.f : alpha);

            ImU32 col = IM_COL32(
                (trailCol >> IM_COL32_R_SHIFT) & 0xFF,
                (trailCol >> IM_COL32_G_SHIFT) & 0xFF,
                (trailCol >> IM_COL32_B_SHIFT) & 0xFF,
                (int)(255.f * alpha * settings.trailColor[3])
            );

            dl->AddLine(
                ImVec2(w2sA.screen.x, w2sA.screen.y),
                ImVec2(w2sB.screen.x, w2sB.screen.y),
                col, 2.f
            );
        }
    }
}

void Visuals::RenderFootsteps(const Roblox& roblox, FeatureSettings& settings, float currentTime) {
    if (!settings.footstepsEnabled) {
        g_footsteps.clear();
        return;
    }

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 footCol = Float4ToU32(settings.footstepsColor);

    const auto* local = roblox.GetLocalPlayerData();

    for (const auto& player : roblox.GetPlayers()) {
        if (!player.isAlive || player.isLocalPlayer) continue;

        float speed = player.velocity.Length();
        if (speed > 2.f) {
            bool shouldSpawn = true;
            for (const auto& fp : g_footsteps) {
                if (fp.screenPos.DistanceTo(Vec2{ 0.f, 0.f }) < 1.f) continue;
            }

            auto w2s = roblox.WorldToScreen(player.position - Vec3{ 0.f, 2.5f, 0.f });
            if (w2s.visible) {
                g_footsteps.push_back({ w2s.screen, currentTime });
            }
        }
    }

    for (auto it = g_footsteps.begin(); it != g_footsteps.end(); ) {
        float age = currentTime - it->spawnTime;
        if (age > 3.f) {
            it = g_footsteps.erase(it);
            continue;
        }

        float alpha = 1.f - (age / 3.f);
        float radius = 4.f + age * 3.f;

        ImU32 col = IM_COL32(
            (footCol >> IM_COL32_R_SHIFT) & 0xFF,
            (footCol >> IM_COL32_G_SHIFT) & 0xFF,
            (footCol >> IM_COL32_B_SHIFT) & 0xFF,
            (int)(255.f * alpha * settings.footstepsColor[3])
        );

        dl->AddCircle(ImVec2(it->screenPos.x, it->screenPos.y), radius, col, 16, 1.5f);
        ++it;
    }
}

void Visuals::ApplyEnvironment(Roblox& roblox, const FeatureSettings& settings) {
    if (settings.fogChangerEnabled) {
        roblox.WriteFogStart(settings.fogStart);
        roblox.WriteFogEnd(settings.fogEnd);
        Vec3 fogCol = { settings.fogColor[0], settings.fogColor[1], settings.fogColor[2] };
        roblox.WriteFogColor(fogCol);
    }

    if (settings.timeChangerEnabled) {
        roblox.WriteClockTime(settings.clockTime);
    }
}
