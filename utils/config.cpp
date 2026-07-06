#include "config.h"
#include "../libs/json/json.hpp"
#include <fstream>
#include <filesystem>
#include <ShlObj.h>

using json = nlohmann::json;

std::string Config::GetConfigDir() {
    char appdata[MAX_PATH];
    if (SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, appdata) != S_OK)
        return "";
    std::string dir = std::string(appdata) + "\\Saviour\\configs";
    std::filesystem::create_directories(dir);
    return dir;
}

void Config::Save(const std::string& name, const FeatureSettings& s) {
    std::string dir = GetConfigDir();
    if (dir.empty()) return;

    json j;

    j["aimbot"]["enabled"] = s.aimbotEnabled;
    j["aimbot"]["fov"] = s.aimbotFOV;
    j["aimbot"]["smoothing"] = s.aimbotSmoothing;
    j["aimbot"]["prediction"] = s.aimbotPrediction;
    j["aimbot"]["bulletSpeed"] = s.predictionBulletSpeed;
    j["aimbot"]["teamCheck"] = s.teamCheck;
    j["aimbot"]["knockCheck"] = s.knockCheck;
    j["aimbot"]["key"] = s.aimbotKey;

    j["triggerbot"]["enabled"] = s.triggerbotEnabled;
    j["triggerbot"]["delay"] = s.triggerbotDelay;
    j["triggerbot"]["key"] = s.triggerbotKey;

    j["esp"]["enabled"] = s.espEnabled;
    j["esp"]["boxes"] = s.espBoxes;
    j["esp"]["boxes3D"] = s.espBoxes3D;
    j["esp"]["healthBars"] = s.espHealthBars;
    j["esp"]["names"] = s.espNames;
    j["esp"]["distance"] = s.espDistance;
    j["esp"]["skeleton"] = s.espSkeleton;
    j["esp"]["preview"] = s.espPreview;
    j["esp"]["key"] = s.espKey;

    auto saveColor = [](json& j, const char* key, const float c[4]) {
        j[key] = { c[0], c[1], c[2], c[3] };
    };

    saveColor(j["esp"], "boxColor", s.espBoxColor);
    saveColor(j["esp"], "skeletonColor", s.espSkeletonColor);
    saveColor(j["esp"], "nameColor", s.espNameColor);
    saveColor(j["esp"], "healthColor", s.espHealthColor);
    saveColor(j["esp"], "distanceColor", s.espDistanceColor);

    j["chams"]["enabled"] = s.chamsEnabled;
    j["chams"]["key"] = s.chamsKey;
    saveColor(j["chams"], "color", s.chamsColor);

    j["trail"]["enabled"] = s.trailEnabled;
    j["trail"]["key"] = s.trailKey;
    saveColor(j["trail"], "color", s.trailColor);

    j["footsteps"]["enabled"] = s.footstepsEnabled;
    j["footsteps"]["key"] = s.footstepsKey;
    saveColor(j["footsteps"], "color", s.footstepsColor);

    j["fog"]["enabled"] = s.fogChangerEnabled;
    j["fog"]["start"] = s.fogStart;
    j["fog"]["end"] = s.fogEnd;
    saveColor(j["fog"], "color", s.fogColor);

    j["time"]["enabled"] = s.timeChangerEnabled;
    j["time"]["clockTime"] = s.clockTime;

    j["fly"]["enabled"] = s.flyEnabled;
    j["fly"]["speed"] = s.flySpeed;
    j["fly"]["key"] = s.flyKey;

    j["speed"]["enabled"] = s.speedEnabled;
    j["speed"]["value"] = s.speedValue;
    j["speed"]["key"] = s.speedKey;

    j["jump"]["enabled"] = s.jumpEnabled;
    j["jump"]["value"] = s.jumpValue;
    j["jump"]["key"] = s.jumpKey;

    j["noclip"]["enabled"] = s.noclipEnabled;
    j["noclip"]["key"] = s.noclipKey;

    j["teleport"]["key"] = s.teleportKey;

    j["misc"]["vsync"] = s.vsync;
    j["misc"]["streamProof"] = s.streamProof;

    std::string path = dir + "\\" + name + ".json";
    std::ofstream file(path);
    if (file.is_open()) {
        file << j.dump(4);
        file.close();
    }
}

bool Config::Load(const std::string& name, FeatureSettings& s) {
    std::string dir = GetConfigDir();
    if (dir.empty()) return false;

    std::string path = dir + "\\" + name + ".json";
    std::ifstream file(path);
    if (!file.is_open()) return false;

    json j;
    try {
        file >> j;
    } catch (...) {
        return false;
    }

    auto loadBool = [&](const json& node, const char* key, bool& val) {
        if (node.contains(key) && node[key].is_boolean()) val = node[key];
    };
    auto loadFloat = [&](const json& node, const char* key, float& val) {
        if (node.contains(key) && node[key].is_number()) val = node[key];
    };
    auto loadInt = [&](const json& node, const char* key, int& val) {
        if (node.contains(key) && node[key].is_number_integer()) val = node[key];
    };
    auto loadColor = [&](const json& node, const char* key, float c[4]) {
        if (node.contains(key) && node[key].is_array() && node[key].size() == 4) {
            c[0] = node[key][0]; c[1] = node[key][1];
            c[2] = node[key][2]; c[3] = node[key][3];
        }
    };

    if (j.contains("aimbot")) {
        auto& n = j["aimbot"];
        loadBool(n, "enabled", s.aimbotEnabled);
        loadFloat(n, "fov", s.aimbotFOV);
        loadFloat(n, "smoothing", s.aimbotSmoothing);
        loadBool(n, "prediction", s.aimbotPrediction);
        loadFloat(n, "bulletSpeed", s.predictionBulletSpeed);
        loadBool(n, "teamCheck", s.teamCheck);
        loadBool(n, "knockCheck", s.knockCheck);
        loadInt(n, "key", s.aimbotKey);
    }

    if (j.contains("triggerbot")) {
        auto& n = j["triggerbot"];
        loadBool(n, "enabled", s.triggerbotEnabled);
        loadFloat(n, "delay", s.triggerbotDelay);
        loadInt(n, "key", s.triggerbotKey);
    }

    if (j.contains("esp")) {
        auto& n = j["esp"];
        loadBool(n, "enabled", s.espEnabled);
        loadBool(n, "boxes", s.espBoxes);
        loadBool(n, "boxes3D", s.espBoxes3D);
        loadBool(n, "healthBars", s.espHealthBars);
        loadBool(n, "names", s.espNames);
        loadBool(n, "distance", s.espDistance);
        loadBool(n, "skeleton", s.espSkeleton);
        loadBool(n, "preview", s.espPreview);
        loadInt(n, "key", s.espKey);
        loadColor(n, "boxColor", s.espBoxColor);
        loadColor(n, "skeletonColor", s.espSkeletonColor);
        loadColor(n, "nameColor", s.espNameColor);
        loadColor(n, "healthColor", s.espHealthColor);
        loadColor(n, "distanceColor", s.espDistanceColor);
    }

    if (j.contains("chams")) {
        auto& n = j["chams"];
        loadBool(n, "enabled", s.chamsEnabled);
        loadInt(n, "key", s.chamsKey);
        loadColor(n, "color", s.chamsColor);
    }

    if (j.contains("trail")) {
        auto& n = j["trail"];
        loadBool(n, "enabled", s.trailEnabled);
        loadInt(n, "key", s.trailKey);
        loadColor(n, "color", s.trailColor);
    }

    if (j.contains("footsteps")) {
        auto& n = j["footsteps"];
        loadBool(n, "enabled", s.footstepsEnabled);
        loadInt(n, "key", s.footstepsKey);
        loadColor(n, "color", s.footstepsColor);
    }

    if (j.contains("fog")) {
        auto& n = j["fog"];
        loadBool(n, "enabled", s.fogChangerEnabled);
        loadFloat(n, "start", s.fogStart);
        loadFloat(n, "end", s.fogEnd);
        loadColor(n, "color", s.fogColor);
    }

    if (j.contains("time")) {
        auto& n = j["time"];
        loadBool(n, "enabled", s.timeChangerEnabled);
        loadFloat(n, "clockTime", s.clockTime);
    }

    if (j.contains("fly")) {
        auto& n = j["fly"];
        loadBool(n, "enabled", s.flyEnabled);
        loadFloat(n, "speed", s.flySpeed);
        loadInt(n, "key", s.flyKey);
    }

    if (j.contains("speed")) {
        auto& n = j["speed"];
        loadBool(n, "enabled", s.speedEnabled);
        loadFloat(n, "value", s.speedValue);
        loadInt(n, "key", s.speedKey);
    }

    if (j.contains("jump")) {
        auto& n = j["jump"];
        loadBool(n, "enabled", s.jumpEnabled);
        loadFloat(n, "value", s.jumpValue);
        loadInt(n, "key", s.jumpKey);
    }

    if (j.contains("noclip")) {
        auto& n = j["noclip"];
        loadBool(n, "enabled", s.noclipEnabled);
        loadInt(n, "key", s.noclipKey);
    }

    if (j.contains("teleport")) {
        loadInt(j["teleport"], "key", s.teleportKey);
    }

    if (j.contains("misc")) {
        auto& n = j["misc"];
        loadBool(n, "vsync", s.vsync);
        loadBool(n, "streamProof", s.streamProof);
    }

    return true;
}

void Config::Delete(const std::string& name) {
    std::string dir = GetConfigDir();
    if (dir.empty()) return;
    std::string path = dir + "\\" + name + ".json";
    std::filesystem::remove(path);
}

void SaveConfig(const char* name, const FeatureSettings& settings) {
    Config::Save(name, settings);
}

void LoadConfig(const char* name, FeatureSettings& settings) {
    Config::Load(name, settings);
}

void DeleteConfig(const char* name) {
    Config::Delete(name);
}
