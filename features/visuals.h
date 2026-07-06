#pragma once
#include "../memory/roblox.h"
#include "../gui/menu.h"
#include <vector>
#include <deque>

struct TrailPoint {
    Vec3 position;
    float time;
};

struct FootstepPoint {
    Vec2 screenPos;
    float spawnTime;
};

namespace Visuals {
    void RenderChams(const Roblox& roblox, const FeatureSettings& settings);
    void RenderTrails(const Roblox& roblox, FeatureSettings& settings, float currentTime);
    void RenderFootsteps(const Roblox& roblox, FeatureSettings& settings, float currentTime);
    void ApplyEnvironment(Roblox& roblox, const FeatureSettings& settings);
}
