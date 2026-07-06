#include "movement.h"
#include <Windows.h>
#include <cmath>

static bool g_flying = false;
static bool g_noclipping = false;

static bool IsKeyDown(int key) {
    if (key == 0) return false;
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

void Movement::Run(Roblox& roblox, FeatureSettings& settings) {
    const auto* local = roblox.GetLocalPlayerData();
    if (!local || !local->isAlive) return;

    if (settings.speedEnabled && (settings.speedKey == 0 || IsKeyDown(settings.speedKey))) {
        roblox.WriteWalkSpeed(settings.speedValue);
    }

    if (settings.jumpEnabled && (settings.jumpKey == 0 || IsKeyDown(settings.jumpKey))) {
        roblox.WriteJumpPower(settings.jumpValue);
    }

    if (settings.flyEnabled && (settings.flyKey == 0 || IsKeyDown(settings.flyKey))) {
        if (!g_flying) g_flying = true;

        Vec3 vel = { 0.f, 0.f, 0.f };
        float speed = settings.flySpeed;

        bool w = (GetAsyncKeyState('W') & 0x8000) != 0;
        bool s = (GetAsyncKeyState('S') & 0x8000) != 0;
        bool a = (GetAsyncKeyState('A') & 0x8000) != 0;
        bool d = (GetAsyncKeyState('D') & 0x8000) != 0;
        bool space = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;

        const auto& cam = roblox.GetCamera();
        float yaw = cam.rotationEuler.y * Math::DEG2RAD;

        Vec3 forward = { sinf(yaw), 0.f, cosf(yaw) };
        Vec3 right = { cosf(yaw), 0.f, -sinf(yaw) };

        if (w) vel = vel + forward * speed;
        if (s) vel = vel - forward * speed;
        if (d) vel = vel + right * speed;
        if (a) vel = vel - right * speed;
        if (space) vel.y += speed;
        if (ctrl) vel.y -= speed;

        if (vel.Length() > 0.01f) {
            roblox.WriteVelocity(local->hrpAddr, vel);
        } else {
            roblox.WriteVelocity(local->hrpAddr, Vec3{ 0.f, 0.f, 0.f });
        }
    } else {
        g_flying = false;
    }

    if (settings.noclipEnabled && (settings.noclipKey == 0 || IsKeyDown(settings.noclipKey))) {
        if (!g_noclipping) g_noclipping = true;

        if (local->characterAddr) {
            roblox.WriteNoclip(local->characterAddr, true);
        }
    } else {
        if (g_noclipping && local->characterAddr) {
            roblox.WriteNoclip(local->characterAddr, false);
        }
        g_noclipping = false;
    }

    if (settings.teleportKey > 0 && IsKeyDown(settings.teleportKey)) {
        const PlayerData* nearest = nullptr;
        float nearestDist = 1e9f;

        for (const auto& player : roblox.GetPlayers()) {
            if (!player.isAlive || player.isLocalPlayer) continue;
            float dist = player.position.DistanceTo(local->position);
            if (dist < nearestDist) {
                nearestDist = dist;
                nearest = &player;
            }
        }

        if (nearest && local->hrpAddr) {
            roblox.WritePosition(local->hrpAddr, nearest->position + Vec3{ 3.f, 0.f, 0.f });
        }
    }
}
