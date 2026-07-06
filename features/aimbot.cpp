#include "aimbot.h"
#include "../libs/imgui/imgui.h"
#include <cmath>
#include <algorithm>
#include <Windows.h>

static Vec3 g_currentAimAngle = { 0.f, 0.f, 0.f };
static bool g_firstRun = true;

void Aimbot::Run(Roblox& roblox, FeatureSettings& settings) {
    if (!settings.aimbotEnabled) { g_firstRun = true; return; }

    bool aimKeyDown = settings.aimbotKey == 0
        ? (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0
        : (GetAsyncKeyState(settings.aimbotKey) & 0x8000) != 0;

    if (!aimKeyDown) { g_firstRun = true; return; }

    const auto* local = roblox.GetLocalPlayerData();
    if (!local || !local->isAlive) return;

    const auto& cam = roblox.GetCamera();
    Vec2 screenCenter = cam.viewportSize * 0.5f;

    const PlayerData* bestTarget = nullptr;
    float bestDist = settings.aimbotFOV;

    for (const auto& player : roblox.GetPlayers()) {
        if (!player.isAlive || player.isLocalPlayer) continue;
        if (settings.teamCheck && local->team == player.team && local->team != 0) continue;
        if (settings.knockCheck && player.health <= 0.f) continue;

        Vec3 targetPos = player.headPosition;

        if (settings.aimbotPrediction) {
            float dist = player.position.DistanceTo(local->position);
            float travelTime = dist / settings.predictionBulletSpeed;
            targetPos = targetPos + player.velocity * travelTime;
        }

        auto w2s = roblox.WorldToScreen(targetPos);
        if (!w2s.visible) continue;

        float screenDist = w2s.screen.DistanceTo(screenCenter);
        if (screenDist < bestDist) {
            bestDist = screenDist;
            bestTarget = &player;
        }
    }

    if (!bestTarget) { g_firstRun = true; return; }

    Vec3 targetPos = bestTarget->headPosition;
    if (settings.aimbotPrediction) {
        float dist = bestTarget->position.DistanceTo(local->position);
        float travelTime = dist / settings.predictionBulletSpeed;
        targetPos = targetPos + bestTarget->velocity * travelTime;
    }

    Vec3 direction = targetPos - cam.position;
    float targetPitch, targetYaw;
    Math::DirectionToAngles(direction, targetPitch, targetYaw);

    Vec3 targetAngle = { targetPitch, targetYaw, 0.f };

    if (g_firstRun) {
        g_currentAimAngle = cam.rotationEuler;
        g_firstRun = false;
    }

    Vec3 smoothed = Math::SmoothAngle(g_currentAimAngle, targetAngle, settings.aimbotSmoothing);
    g_currentAimAngle = smoothed;

    roblox.WriteCameraRotation(smoothed);
}

void Aimbot::RenderFOV(const FeatureSettings& settings) {
    if (!settings.aimbotEnabled) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 mousePos = ImGui::GetIO().MousePos;

    dl->AddCircle(mousePos, settings.aimbotFOV, IM_COL32(255, 255, 255, 80), 64, 1.f);
}

void Aimbot::RunTriggerbot(Roblox& roblox, FeatureSettings& settings) {
    if (!settings.triggerbotEnabled) return;

    bool triggerKeyDown = settings.triggerbotKey == 0
        ? true
        : (GetAsyncKeyState(settings.triggerbotKey) & 0x8000) != 0;

    if (!triggerKeyDown) return;

    const auto* local = roblox.GetLocalPlayerData();
    if (!local || !local->isAlive) return;

    const auto& cam = roblox.GetCamera();
    Vec2 screenCenter = cam.viewportSize * 0.5f;

    for (const auto& player : roblox.GetPlayers()) {
        if (!player.isAlive || player.isLocalPlayer) continue;
        if (settings.teamCheck && local->team == player.team && local->team != 0) continue;

        Vec3 halfSize = player.size * 0.5f;
        Vec3 min = player.position - halfSize;
        Vec3 max = player.position + halfSize;

        Vec3 dir = (player.headPosition - cam.position).Normalized();

        float tMin = (min.x - cam.position.x) / (dir.x != 0.f ? dir.x : 0.0001f);
        float tMax = (max.x - cam.position.x) / (dir.x != 0.f ? dir.x : 0.0001f);
        if (tMin > tMax) std::swap(tMin, tMax);

        float tyMin = (min.y - cam.position.y) / (dir.y != 0.f ? dir.y : 0.0001f);
        float tyMax = (max.y - cam.position.y) / (dir.y != 0.f ? dir.y : 0.0001f);
        if (tyMin > tyMax) std::swap(tyMin, tyMax);

        if (tMin > tyMax || tyMin > tMax) continue;
        float tEnter = std::max(tMin, tyMin);
        float tExit = std::min(tMax, tyMax);

        float tzMin = (min.z - cam.position.z) / (dir.z != 0.f ? dir.z : 0.0001f);
        float tzMax = (max.z - cam.position.z) / (dir.z != 0.f ? dir.z : 0.0001f);
        if (tzMin > tzMax) std::swap(tzMin, tzMax);

        if (tEnter > tzMax || tzMin > tExit) continue;

        if (settings.triggerbotDelay > 0.f)
            Sleep((DWORD)settings.triggerbotDelay);

        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
        Sleep(30);
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
        return;
    }
}
