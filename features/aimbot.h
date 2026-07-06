#pragma once
#include "../memory/roblox.h"
#include "../gui/menu.h"

namespace Aimbot {
    void Run(Roblox& roblox, FeatureSettings& settings);
    void RenderFOV(const FeatureSettings& settings);
    void RunTriggerbot(Roblox& roblox, FeatureSettings& settings);
}
