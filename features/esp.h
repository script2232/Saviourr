#pragma once
#include "../memory/roblox.h"
#include "../gui/menu.h"

namespace ESP {
    void Render(const Roblox& roblox, const FeatureSettings& settings);
    void RenderPreview(const FeatureSettings& settings);
}
