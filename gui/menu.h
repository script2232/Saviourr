#pragma once
#include "../libs/imgui/imgui.h"

struct FeatureSettings {
    bool aimbotEnabled = false;
    float aimbotFOV = 120.f;
    float aimbotSmoothing = 5.f;
    bool aimbotPrediction = true;
    float predictionBulletSpeed = 1600.f;
    bool teamCheck = true;
    bool knockCheck = true;
    int aimbotKey = 0;

    bool triggerbotEnabled = false;
    float triggerbotDelay = 50.f;
    int triggerbotKey = 0;

    bool espEnabled = false;
    bool espBoxes = true;
    bool espBoxes3D = false;
    bool espHealthBars = true;
    bool espNames = true;
    bool espDistance = false;
    bool espSkeleton = true;
    bool espPreview = false;
    float espBoxColor[4] = { 1.f, 1.f, 1.f, 1.f };
    float espSkeletonColor[4] = { 1.f, 1.f, 1.f, 1.f };
    float espNameColor[4] = { 1.f, 1.f, 1.f, 1.f };
    float espHealthColor[4] = { 0.3f, 1.f, 0.3f, 1.f };
    float espDistanceColor[4] = { 0.7f, 0.7f, 0.7f, 1.f };
    int espKey = 0;

    bool chamsEnabled = false;
    float chamsColor[4] = { 1.f, 0.3f, 0.3f, 0.8f };
    int chamsKey = 0;

    bool trailEnabled = false;
    float trailColor[4] = { 0.5f, 0.8f, 1.f, 1.f };
    int trailKey = 0;

    bool footstepsEnabled = false;
    float footstepsColor[4] = { 1.f, 1.f, 1.f, 0.6f };
    int footstepsKey = 0;

    bool fogChangerEnabled = false;
    float fogStart = 0.f;
    float fogEnd = 500.f;
    float fogColor[4] = { 0.5f, 0.5f, 0.5f, 1.f };

    bool timeChangerEnabled = false;
    float clockTime = 14.f;

    bool flyEnabled = false;
    float flySpeed = 50.f;
    int flyKey = 0;

    bool speedEnabled = false;
    float speedValue = 16.f;
    int speedKey = 0;

    bool jumpEnabled = false;
    float jumpValue = 50.f;
    int jumpKey = 0;

    bool noclipEnabled = false;
    int noclipKey = 0;

    int teleportKey = 0;

    bool vsync = true;
    bool streamProof = false;
};

namespace Menu {
    void Render(FeatureSettings& settings);

    extern int g_activeTab;
}
