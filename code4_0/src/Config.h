#pragma once
#include "AppMeta.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include "../ui/SettingsWindow.h"

namespace cfg_detail {
inline int safeInt(const std::string &s, int fallback) { try { return std::stoi(s); } catch (...) { return fallback; } }
}

bool configExists()
{
    std::ifstream f(AppMeta::ConfigFile);
    return f.good();
}

void saveConfig(const AppSettings &cfg)
{
    std::ofstream out(AppMeta::ConfigFile);
    if (!out.is_open())
        return;

    // Первые 6 строк сохраняем в старом порядке для обратной совместимости
    out << cfg.catCount << "\n"
        << cfg.scale << "\n"
        << cfg.catAlpha << "\n"
        << (cfg.showHud ? 1 : 0) << "\n"
        << (cfg.allowSurfaceClimb ? 1 : 0) << "\n"
        << cfg.skinIndex << "\n";

    // Новые параметры версии 2.1
    out << "effectMode=" << cfg.effectMode << "\n"
        << "enableCatCollisions=" << (cfg.enableCatCollisions ? 1 : 0) << "\n"
        << "captureVisible=" << (cfg.captureVisible ? 1 : 0) << "\n"
        << "autoUpdate=" << (cfg.autoUpdate ? 1 : 0) << "\n"
        << "dayNightEnabled=" << (cfg.dayNightEnabled ? 1 : 0) << "\n"
        << "dayNightSpeed=" << cfg.dayNightSpeed << "\n"
        << "showCelestials=" << (cfg.showCelestials ? 1 : 0) << "\n"
        << "sleepDelaySec=" << cfg.sleepDelaySec << "\n"
        << "themeMode=" << cfg.themeMode << "\n"
        << "musicReaction=" << (cfg.musicReaction ? 1 : 0) << "\n"
        << "trampolineMode=" << (cfg.trampolineMode ? 1 : 0) << "\n"
        << "trampolineCount=" << cfg.trampolineCount << "\n"
        << "trampolineScale=" << cfg.trampolineScale << "\n"
        << "catSounds=" << (cfg.catSounds ? 1 : 0) << "\n"
        << "snowSize=" << cfg.snowSize << "\n";

    for (int i = 0; i < HK_COUNT; ++i)
    {
        const auto &hk = cfg.keys[i];
        out << "hk_" << i << "=" << hk.vk << " "
            << (hk.ctrl ? 1 : 0) << " "
            << (hk.alt ? 1 : 0) << " "
            << (hk.shift ? 1 : 0) << " "
            << (hk.requireA ? 1 : 0) << "\n";
    }
}

AppSettings loadConfig()
{
    AppSettings cfg;
    std::ifstream in(AppMeta::ConfigFile);
    if (!in.is_open())
        return cfg;

    int hudFlag = 1, surfFlag = 1;
    if (in >> cfg.catCount >> cfg.scale >> cfg.catAlpha >> hudFlag >> surfFlag >> cfg.skinIndex)
    {
        cfg.catCount = std::max(0, std::min(50, cfg.catCount));
        cfg.scale = std::max(2, std::min(10, cfg.scale));
        cfg.catAlpha = std::max(25, std::min(255, cfg.catAlpha));
        cfg.showHud = (hudFlag != 0);
        cfg.allowSurfaceClimb = (surfFlag != 0);
        cfg.skinIndex = std::max(0, std::min(getSkinCount() - 1, cfg.skinIndex));
    }

    std::string line;
    while (std::getline(in, line))
    {
        size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        if (key == "effectMode")
            cfg.effectMode = std::max(0, std::min(5, cfg_detail::safeInt(val, 0)));
        else if (key == "enableCatCollisions")
            cfg.enableCatCollisions = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "captureVisible")
            cfg.captureVisible = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "autoUpdate")
            cfg.autoUpdate = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "dayNightEnabled")
            cfg.dayNightEnabled = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "dayNightSpeed")
            cfg.dayNightSpeed = std::max(1, std::min(50, cfg_detail::safeInt(val, 0)));
        else if (key == "showCelestials")
            cfg.showCelestials = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "sleepDelaySec")
            cfg.sleepDelaySec = std::max(1, std::min(60, cfg_detail::safeInt(val, 0)));
        else if (key == "themeMode")
            cfg.themeMode = std::max(0, std::min(2, cfg_detail::safeInt(val, 0)));
        else if (key == "musicReaction")
            cfg.musicReaction = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "trampolineMode")
            cfg.trampolineMode = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "trampolineCount")
            cfg.trampolineCount = std::max(1, std::min(10, cfg_detail::safeInt(val, 0)));
        else if (key == "trampolineScale")
            cfg.trampolineScale = std::max(2, std::min(10, cfg_detail::safeInt(val, 0)));

        else if (key == "catSounds")
            cfg.catSounds = (cfg_detail::safeInt(val, 0) != 0);
        else if (key == "snowSize")
            cfg.snowSize = std::max(1, std::min(6, cfg_detail::safeInt(val, 0)));

        else if (key.rfind("hk_", 0) == 0)
        {
            int idx = std::stoi(key.substr(3));
            if (idx >= 0 && idx < HK_COUNT)
            {
                std::istringstream iss(val);
                int vk = 0, c = 1, a = 1, s = 0, reqA = 1;
                if (iss >> vk >> c >> a >> s >> reqA)
                {
                    cfg.keys[idx] = {vk, c != 0, a != 0, s != 0, reqA != 0};
                }
            }
        }
    }
    return cfg;
}
