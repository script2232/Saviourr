#pragma once
#include "../gui/menu.h"
#include <string>

namespace Config {
    void Save(const std::string& name, const FeatureSettings& settings);
    bool Load(const std::string& name, FeatureSettings& settings);
    void Delete(const std::string& name);
    std::string GetConfigDir();
}

void SaveConfig(const char* name, const FeatureSettings& settings);
void LoadConfig(const char* name, FeatureSettings& settings);
void DeleteConfig(const char* name);
