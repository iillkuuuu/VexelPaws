#ifndef ID_TRAY_PET_ALL
#define ID_TRAY_PET_ALL 1007
#endif
#ifndef ID_TRAY_CONTROL_CAT
#define ID_TRAY_CONTROL_CAT 1008
#endif
#include "src/AppMeta.h"
#include "core/GhostOverlay.h"
#include "core/ScreenEffects.h"
#include "core/AutoUpdater.h"
#include "core/CatAudio.h"
#include "skins/CatSkins.h"
#include "ui/DisclaimerText.h"
#include "ui/FirstRunWindow.h"
#include "ui/SettingsWindow.h"

#include <dwmapi.h>
#include <shellapi.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_SETTINGS 1001
#define ID_TRAY_ADD_CAT 1002
#define ID_TRAY_REM_CAT 1003
#define ID_TRAY_HIDE 1004
#define ID_TRAY_UPDATE 1005
#define ID_TRAY_EXIT 1006

#include "src/Types.h"
#include "src/Config.h"
#include "src/WindowTracker.h"

#include "src/TrayMenu.h"
#include "src/Hotkeys.h"

int main()
{
    SetProcessDPIAware();
    applyAppMenuTheme(1); // Включаем поддержку тёмного меню до инициализации окон

    HANDLE hSingleMutex = CreateMutexA(NULL, TRUE, AppMeta::SingleInstanceMutex);
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        Sleep(1500);
        ReleaseMutex(hSingleMutex);
        CloseHandle(hSingleMutex);
        hSingleMutex = CreateMutexA(NULL, TRUE, AppMeta::SingleInstanceMutex);
        if (GetLastError() == ERROR_ALREADY_EXISTS)
            return 0;
    }

    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    std::string dir(exePath);
    SetCurrentDirectoryA(dir.substr(0, dir.find_last_of("\\/")).c_str());

    std::string cmdArgs(GetCommandLineA());
    bool justUpdated = (cmdArgs.find("--updated") != std::string::npos);

    AppSettings cfg;
    if (!configExists())
    {
        FirstRunResult fr = FirstRunUI::showFirstRunWindow(DisclaimerText::BODY, DisclaimerText::TITLE);
        if (!fr.accepted)
            return 0;

        AppSystem::setAutoStart(fr.enableAutoStart);
        cfg.autoStart = fr.enableAutoStart;
        cfg.autoUpdate = fr.enableAutoUpdate;
        AppSystem::autoUpdate = fr.enableAutoUpdate;
        saveConfig(cfg);
    }
    else
    {
        cfg = loadConfig();
        cfg.autoStart = AppSystem::isAutoStartEnabled();
        if (cfg.autoStart)
            AppSystem::setAutoStart(true);
        AppSystem::autoUpdate = cfg.autoUpdate;
    }

    if (!justUpdated && cfg.autoUpdate)
    {
        if (AppSystem::checkAndInstallUpdate(true))
            return 0;
    }

    g_trayDarkTheme = (cfg.themeMode == 2) || (cfg.themeMode == 0 && SettingsUI::isSystemDarkTheme());

    GhostOverlay screen;
    screen.setCaptureVisible(cfg.captureVisible);

    WNDCLASSA trayWc = {};
    trayWc.lpfnWndProc = TrayWndProc;
    trayWc.hInstance = GetModuleHandleA(NULL);
    trayWc.lpszClassName = AppMeta::TrayClass;
    RegisterClassA(&trayWc);
    HWND trayHwnd = CreateWindowA(AppMeta::TrayClass, AppMeta::TrayWindowTitle, 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, trayWc.hInstance, NULL);

    NOTIFYICONDATAA nid = {sizeof(NOTIFYICONDATAA), trayHwnd, 1, NIF_ICON | NIF_MESSAGE | NIF_TIP, WM_TRAYICON, LoadIconA(NULL, MAKEINTRESOURCEA(32512))};
    strcpy_s(nid.szTip, (std::string(AppMeta::FullTitle)).c_str());
    Shell_NotifyIconA(NIM_ADD, &nid);

    std::random_device rd;
    std::mt19937 rng(rd() ^ GetTickCount());

    int primW = GetSystemMetrics(SM_CXSCREEN);
    int primH = GetSystemMetrics(SM_CYSCREEN);
    RECT workRect = {0, 0, primW, primH};
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &workRect, 0);
    int primFloorY = workRect.bottom;

    int scale = cfg.scale;
    int catSize = 16 * scale;
    int catAlpha = cfg.catAlpha;
    int currentSkinIdx = cfg.skinIndex;
    bool showHud = cfg.showHud;
    bool allowSurfaceClimb = cfg.allowSurfaceClimb;
    bool enableCatCollisions = cfg.enableCatCollisions;
    bool captureVisible = cfg.captureVisible;

    CatList cats;
    for (int i = 0; i < cfg.catCount; ++i)
    {
        Cat c;
        c.x = (primW / 2.0f) + (i - cfg.catCount / 2.0f) * 10.0f;
        c.y = 100.0f;
        c.animOffset = i * 17;
        c.palette = getRandomNaturalPalette(rng);
        c.currentPlatform = {nullptr, 0, primW, primFloorY, primFloorY + 500, true};
        c.autoTargetX = c.x;
        cats.push_back(c);
    }

    int animTimer = 0, thiefCatIdx = -1, playDir = 1, playTimer = 0, draggedCatIdx = -1, controlledCatIdx = -1, mouseIdleFrames = 0, alphaHoldTimer = 0;
    bool prevRmbDown = false;
    bool followMouse = true, autonomousLife = cfg.autonomousLife, isHidden = false;
    bool stealCursorMode = cfg.stealCursorMode, yarnMode = cfg.yarnMode, laserMode = cfg.laserMode;
    bool currentClickThrough = true, screenClearedWhileHidden = false;
    bool hkTrig[HK_COUNT] = {false};

    float laserAngle = 0.0f;
    float laserDist = 180.0f;
    int laserClickCooldown = 0;

    float dragOffsetX = 0.0f, dragOffsetY = 0.0f;
    POINT lastSetMousePos = {-1, -1}, dragStartMouse = {0, 0}, prevMouse = screen.getMousePos();
    YarnList yarns;

    ScreenEffects effects;
    effects.snowSizeMult = cfg.snowSize;
    effects.dayNightEnabled = cfg.dayNightEnabled;
    effects.dayNightSpeed = cfg.dayNightSpeed / 10.0f;
    effects.showCelestials = cfg.showCelestials;
    effects.setMode((EffectMode)cfg.effectMode, screen.getWidth(), rng);

    CatAudioEngine audio;
    bool musicReaction = cfg.musicReaction;
    bool trampolineMode = cfg.trampolineMode;
    audio.soundEnabled = cfg.catSounds;
    audio.setMusicReaction(musicReaction);

    struct TrampolineItem
    {
        float x = 0.0f, y = 120.0f, velY = 0.0f;
        int bounceAnim = 0;
    };
    int trampolineScale = cfg.trampolineScale;
    std::vector<TrampolineItem> trampolines;
    auto syncTrampolines = [&](int targetCount)
    {
        while ((int)trampolines.size() < targetCount)
        {
            float sx = primW * 0.25f + (trampolines.size() * 90.0f);
            if (sx > primW - 100)
                sx = (float)(100 + (rng() % std::max(1, primW - 200)));
            trampolines.push_back({sx, 120.0f, 0.0f, 0});
        }
        while ((int)trampolines.size() > targetCount)
            trampolines.pop_back();
    };
    syncTrampolines(cfg.trampolineCount);
    int draggedTrampIdx = -1;
    float trampDragOffX = 0.0f, trampDragOffY = 0.0f;

    int screenL = screen.getLeft();
    int screenT = screen.getTop();
    int screenR = screenL + screen.getWidth();
    int screenB = screenT + screen.getHeight();

    auto syncSettingsToCfg = [&]()
    {
        cfg.catCount = (int)cats.size();
        cfg.scale = scale;
        cfg.catAlpha = catAlpha;
        cfg.skinIndex = currentSkinIdx;
        cfg.effectMode = (int)effects.getMode();
        cfg.stealCursorMode = stealCursorMode;
        cfg.yarnMode = yarnMode;
        cfg.autonomousLife = autonomousLife;
        cfg.allowSurfaceClimb = allowSurfaceClimb;
        cfg.enableCatCollisions = enableCatCollisions;
        cfg.laserMode = laserMode;
        cfg.dayNightEnabled = effects.dayNightEnabled;
        cfg.dayNightSpeed = (int)std::round(effects.dayNightSpeed * 10.0f);
        cfg.showCelestials = effects.showCelestials;
        cfg.captureVisible = captureVisible;
        cfg.showHud = showHud;
        cfg.musicReaction = musicReaction;
        cfg.trampolineMode = trampolineMode;
        cfg.trampolineCount = (int)trampolines.size();
        cfg.trampolineScale = trampolineScale;
        cfg.catSounds = audio.soundEnabled;
        saveConfig(cfg);
    };

    auto spawnYarnForIndex = [&](size_t idx) -> Yarn
    {
        Yarn y;
        y.size = std::max(24, scale * 7);
        y.x = std::max((float)(screenL + 40), std::min((float)(screenR - y.size - 40), cats[idx].x + (rng() % 120 - 60)));
        y.y = (float)(screenT + 30 + (idx % 3) * 25);
        y.velX = (rng() % 2 == 0 ? 1.0f : -1.0f) * (4.0f + (rng() % 5));
        y.velY = 0.0f;
        return y;
    };

    auto addOneCat = [&]()
    {
        if (cats.size() >= 50)
            return;
        Cat newCat;
        float baseX = cats.empty() ? (primW / 2.0f) : (cats.back().x - 20.0f);
        newCat.x = std::max((float)(screenL + 30), std::min((float)(screenR - catSize - 30), baseX));
        newCat.y = 60.0f;
        newCat.animOffset = (int)(cats.size() * 17);
        newCat.palette = getRandomNaturalPalette(rng);
        newCat.currentPlatform = {nullptr, 0, primW, primFloorY, primFloorY + 500, true};
        newCat.autoTargetX = (float)(100 + rng() % std::max(1, primW - 200));
        cats.push_back(newCat);
        if (yarnMode)
            yarns.push_back(spawnYarnForIndex(cats.size() - 1));
        syncSettingsToCfg();
    };

    auto removeOneCat = [&]()
    {
        if (cats.empty())
            return;
        cats.pop_back();
        if (!yarns.empty())
            yarns.pop_back();
        if (thiefCatIdx >= (int)cats.size())
            thiefCatIdx = -1;
        if (draggedCatIdx >= (int)cats.size())
            draggedCatIdx = -1;
        if (controlledCatIdx >= (int)cats.size())
            controlledCatIdx = -1;
        syncSettingsToCfg();
    };

    auto toggleYarn = [&]()
    {
        yarnMode = !yarnMode;
        yarns.clear();
        if (yarnMode)
        {
            followMouse = true;
            for (size_t i = 0; i < cats.size(); ++i)
            {
                cats[i].isSleeping = false;
                yarns.push_back(spawnYarnForIndex(i));
            }
        }
    };

    auto toggleHideCats = [&]()
    {
        isHidden = !isHidden;
        thiefCatIdx = -1;
        draggedCatIdx = -1;
        if (!isHidden)
        {
            screenClearedWhileHidden = false;
            int q = 0;
            for (size_t i = 0; i < cats.size(); ++i)
            {
                cats[i].isClimbing = cats[i].isSurfaceClimbing = cats[i].isSleeping = false;
                cats[i].ledgeVaultFrames = 0;
                cats[i].velY = 0.0f;
                if (cats[i].x >= screenR - catSize)
                {
                    cats[i].x = (float)(screenR + 10 + q * (catSize + 10));
                    cats[i].y = (float)(primFloorY - catSize);
                    cats[i].onGround = true;
                    cats[i].currentPlatform = {nullptr, 0, primW, primFloorY, primFloorY + 500, true};
                    q++;
                }
            }
        }
    };

    auto cycleEffect = [&]()
    {
        EffectMode nextMode = EffectMode::None;
        if (effects.getMode() == EffectMode::None)
        {
            nextMode = EffectMode::Snow;
            currentSkinIdx = 8;
        }
        else if (effects.getMode() == EffectMode::Snow)
        {
            nextMode = EffectMode::Snowdrifts;
            currentSkinIdx = 8;
        }
        else if (effects.getMode() == EffectMode::Snowdrifts)
        {
            nextMode = EffectMode::Party;
            currentSkinIdx = 9;
        }
        else if (effects.getMode() == EffectMode::Party)
        {
            nextMode = EffectMode::Sakura;
        }
        else if (effects.getMode() == EffectMode::Sakura)
        {
            nextMode = EffectMode::Fireflies;
        }
        else
        {
            nextMode = EffectMode::None;
            currentSkinIdx = 0;
        }
        effects.setMode(nextMode, screen.getWidth(), rng);
        syncSettingsToCfg();
    };

    auto openSettingsDialog = [&]()
    {
        if (laserMode)
        {
            laserMode = false;
            screen.updateLockedCursor(false, primW / 2, primH / 2);
        }
        syncSettingsToCfg();

        std::vector<std::string> skinNames;
        for (int i = 0; i < getSkinCount(); ++i)
            skinNames.push_back(getSkinSet(i).skinName);

        bool wantUpdateNow = false;
        if (SettingsUI::showSettingsWindow(cfg, skinNames, &wantUpdateNow))
        {
            int targetCount = cfg.catCount;
            while ((int)cats.size() < targetCount)
                addOneCat();
            while ((int)cats.size() > targetCount)
                removeOneCat();

            int oldSize = catSize;
            scale = cfg.scale;
            catSize = 16 * scale;
            for (auto &y : yarns)
                y.size = std::max(24, scale * 7);
            for (auto &c : cats)
            {
                c.y = (c.y + oldSize) - catSize;
                c.x = (c.x + oldSize / 2.0f) - catSize / 2.0f;
            }

            catAlpha = cfg.catAlpha;
            currentSkinIdx = cfg.skinIndex;
            if ((int)effects.getMode() != cfg.effectMode || effects.snowSizeMult != cfg.snowSize)
            {
                effects.snowSizeMult = cfg.snowSize;
                effects.setMode((EffectMode)cfg.effectMode, screen.getWidth(), rng);
            }

            stealCursorMode = cfg.stealCursorMode;
            if (yarnMode != cfg.yarnMode)
                toggleYarn();
            autonomousLife = cfg.autonomousLife;
            allowSurfaceClimb = cfg.allowSurfaceClimb;
            enableCatCollisions = cfg.enableCatCollisions;
            laserMode = cfg.laserMode;

            effects.dayNightEnabled = cfg.dayNightEnabled;
            effects.dayNightSpeed = cfg.dayNightSpeed / 10.0f;
            effects.showCelestials = cfg.showCelestials;

            AppSystem::setAutoStart(cfg.autoStart);
            AppSystem::autoUpdate = cfg.autoUpdate;

            captureVisible = cfg.captureVisible;
            screen.setCaptureVisible(captureVisible);
            showHud = cfg.showHud;

            musicReaction = cfg.musicReaction;
            audio.setMusicReaction(musicReaction);
            trampolineMode = cfg.trampolineMode;
            trampolineScale = cfg.trampolineScale;
            syncTrampolines(cfg.trampolineCount);
            audio.soundEnabled = cfg.catSounds;

            g_trayDarkTheme = (cfg.themeMode == 2) || (cfg.themeMode == 0 && SettingsUI::isSystemDarkTheme());
            saveConfig(cfg);
        }
        if (wantUpdateNow)
        {
            if (AppSystem::checkAndInstallUpdate(false))
                PostQuitMessage(0);
        }
    };

    while (screen.update(60))
    {
        if (g_trayCommand != 0)
        {
            int cmd = g_trayCommand;
            g_trayCommand = 0;
            if (cmd == ID_TRAY_CONTROL_CAT)
            {
                controlledCatIdx = cats.empty() ? -1 : ((controlledCatIdx + 1) >= (int)cats.size() ? -1 : (controlledCatIdx + 1));
            }
            if (cmd == ID_TRAY_EXIT)
                break;
            else if (cmd == ID_TRAY_SETTINGS)
                openSettingsDialog();
            else if (cmd == ID_TRAY_ADD_CAT)
                addOneCat();
            else if (cmd == ID_TRAY_REM_CAT)
                removeOneCat();
            else if (cmd == ID_TRAY_HIDE)
                toggleHideCats();
            else if (cmd == ID_TRAY_UPDATE)
            {
                if (AppSystem::checkAndInstallUpdate(false))
                    break;
            }
        }

        if (isHotkeyDown(screen, cfg.keys[HK_EXIT]))
            break;

        auto checkBind = [&](HotkeyAction act) -> bool
        {
            bool down = isHotkeyDown(screen, cfg.keys[act]);
            if (down && !hkTrig[act])
            {
                hkTrig[act] = true;
                return true;
            }
            if (!down)
                hkTrig[act] = false;
            return false;
        };

        if (checkBind(HK_HIDE))
            toggleHideCats();
        if (checkBind(HK_HUD))
        {
            showHud = !showHud;
            syncSettingsToCfg();
        }
        if (checkBind(HK_CAPTURE))
        {
            captureVisible = !captureVisible;
            screen.setCaptureVisible(captureVisible);
            syncSettingsToCfg();
        }
        if (checkBind(HK_COLLISION))
        {
            enableCatCollisions = !enableCatCollisions;
            syncSettingsToCfg();
        }
        if (checkBind(HK_LASER) && !isHidden)
        {
            laserMode = !laserMode;
            if (laserMode)
            {
                stealCursorMode = false;
                autonomousLife = false;
                followMouse = true;
                for (auto &c : cats)
                    c.isSleeping = false;
            }
        }
        if (checkBind(HK_STEAL) && !isHidden)
        {
            stealCursorMode = !stealCursorMode;
            thiefCatIdx = -1;
            if (stealCursorMode)
            {
                autonomousLife = false;
                laserMode = false;
                followMouse = true;
            }
        }
        if (checkBind(HK_YARN) && !isHidden)
            toggleYarn();
        if (checkBind(HK_AUTO) && !isHidden)
        {
            autonomousLife = !autonomousLife;
            if (autonomousLife)
            {
                stealCursorMode = false;
                laserMode = false;
                followMouse = true;
                for (auto &c : cats)
                {
                    c.isSleeping = false;
                    c.autoDecisionTimer = 0;
                }
            }
        }
        if (checkBind(HK_CLAWS))
        {
            allowSurfaceClimb = !allowSurfaceClimb;
            syncSettingsToCfg();
            if (!allowSurfaceClimb)
                for (auto &c : cats)
                {
                    c.isSurfaceClimbing = false;
                    c.chosenWallSide = 0;
                }
        }
        if (checkBind(HK_SKIN))
        {
            currentSkinIdx = (currentSkinIdx + 1) % getSkinCount();
            syncSettingsToCfg();
        }
        if (checkBind(HK_EFFECT))
            cycleEffect();
        if (checkBind(HK_ADD_CAT))
            addOneCat();
        if (checkBind(HK_REM_CAT))
            removeOneCat();
        if (checkBind(HK_SCALE_UP) && scale < 10)
        {
            int oldSize = catSize;
            scale++;
            catSize = 16 * scale;
            for (auto &y : yarns)
                y.size = std::max(24, scale * 7);
            for (auto &c : cats)
            {
                c.y = (c.y + oldSize) - catSize;
                c.x = (c.x + oldSize / 2.0f) - catSize / 2.0f;
            }
            syncSettingsToCfg();
        }
        if (checkBind(HK_SCALE_DOWN) && scale > 2)
        {
            int oldSize = catSize;
            scale--;
            catSize = 16 * scale;
            for (auto &y : yarns)
                y.size = std::max(24, scale * 7);
            for (auto &c : cats)
            {
                c.y = (c.y + oldSize) - catSize;
                c.x = (c.x + oldSize / 2.0f) - catSize / 2.0f;
            }
            syncSettingsToCfg();
        }
        if (checkBind(HK_MUSIC))
        {
            musicReaction = !musicReaction;
            audio.setMusicReaction(musicReaction);
            syncSettingsToCfg();
        }
        if (checkBind(HK_TRAMPOLINE))
        {
            trampolineMode = !trampolineMode;
            if (trampolineMode && !trampolines.empty())
            {
                POINT curPt = screen.getMousePos();
                int trampSize = 16 * trampolineScale;
                trampolines[0].x = (float)curPt.x - trampSize * 0.5f;
                trampolines[0].y = (float)curPt.y - trampSize;
                trampolines[0].velY = 0.0f;
            }
            syncSettingsToCfg();
        }
        if (checkBind(HK_SOUND))
        {
            audio.soundEnabled = !audio.soundEnabled;
            if (audio.soundEnabled)
                audio.playMeow();
            syncSettingsToCfg();
        }
        if (checkBind(HK_SIT) && !isHidden)
        {
            followMouse = !followMouse;
            if (!followMouse)
            {
                thiefCatIdx = -1;
                autonomousLife = false;
                laserMode = false;
            }
            for (auto &c : cats)
                c.isSleeping = false;
        }
        // Обновление лазерной указки (поворот и дальность от смещения мыши)
        int laserOriginX = primW / 2;
        int laserOriginY = primH / 2;
        int laserDotX = laserOriginX;
        int laserDotY = laserOriginY;
        if (laserMode && !isHidden)
        {
            POINT delta = screen.updateLockedCursor(true, laserOriginX, laserOriginY);
            laserAngle += delta.x * 0.008f;
            laserDist = std::max(25.0f, std::min((float)std::max(screen.getWidth(), screen.getHeight()), laserDist - delta.y * 1.2f));
            laserDotX = std::max(screenL + 5, std::min(screenR - 5, laserOriginX + (int)(std::cos(laserAngle) * laserDist)));
            laserDotY = std::max(screenT + 5, std::min(screenB - 5, laserOriginY + (int)(std::sin(laserAngle) * laserDist)));
            if (laserClickCooldown > 0)
                laserClickCooldown--;
        }
        else
        {
            screen.updateLockedCursor(false, laserOriginX, laserOriginY);
        }
        bool allHiddenOffscreen = true;
        for (const auto &c : cats)
            if (c.x <= screenR + 20)
            {
                allHiddenOffscreen = false;
                break;
            }
        if (isHidden && allHiddenOffscreen)
        {
            if (!currentClickThrough)
            {
                screen.setClickThrough(true);
                currentClickThrough = true;
            }
            if (!screenClearedWhileHidden)
            {
                screen.clear();
                screen.present();
                screenClearedWhileHidden = true;
            }
            continue;
        }

        float sizeMult = scale / 4.0f;
        float moveSpeed = 8.5f * sizeMult;
        float jumpPower = -11.8f * std::sqrt(sizeMult);
        float sideClimbSpeed = 5.2f * sizeMult;
        float surfaceClimbSpeed = sideClimbSpeed * 0.45f;

        POINT mouse = screen.getMousePos();
        bool lmbPressed = screen.isKeyPressed(VK_LBUTTON);
        bool lmbDown = screen.isKeyDown(VK_LBUTTON);
        animTimer++;

        if (!laserMode && (std::abs(mouse.x - prevMouse.x) > 6 || std::abs(mouse.y - prevMouse.y) > 6))
        {
            mouseIdleFrames = 0;
            if (!autonomousLife)
                for (auto &c : cats)
                    c.isSleeping = false;
        }
        else if (!laserMode)
            mouseIdleFrames++;

        bool hoveringAnyCat = false;
        int hoveredTrampIdx = -1;
        int trampSize = 16 * trampolineScale;

        if (trampolineMode && !isHidden && !laserMode)
        {
            for (int ti = (int)trampolines.size() - 1; ti >= 0; --ti)
            {
                if (mouse.x >= trampolines[ti].x && mouse.x <= trampolines[ti].x + trampSize &&
                    mouse.y >= trampolines[ti].y && mouse.y <= trampolines[ti].y + trampSize)
                {
                    hoveredTrampIdx = ti;
                    break;
                }
            }
        }

        if (!isHidden && thiefCatIdx == -1 && !laserMode)
        {
            for (const auto &c : cats)
            {
                if (mouse.x >= c.x && mouse.x <= c.x + catSize && mouse.y >= c.y && mouse.y <= c.y + catSize)
                {
                    hoveringAnyCat = true;
                    break;
                }
            }
        }

        bool rmbNow = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        bool rmbPressed = rmbNow && !prevRmbDown;
        prevRmbDown = rmbNow;
        if (rmbPressed && !isHidden)
        {
            POINT cpt{};
            GetCursorPos(&cpt);
            for (int ci = (int)cats.size() - 1; ci >= 0; --ci)
            {
                if (cpt.x >= (int)cats[ci].x && cpt.x <= (int)cats[ci].x + catSize && cpt.y >= (int)cats[ci].y && cpt.y <= (int)cats[ci].y + catSize)
                {
                    controlledCatIdx = (controlledCatIdx == ci) ? -1 : ci;
                    cats[ci].isSleeping = false;
                    cats[ci].loveTimer = 35;
                    break;
                }
            }
        }
        bool shouldBlockClicks = (!isHidden && !laserMode && (draggedCatIdx != -1 || draggedTrampIdx != -1 || ((hoveringAnyCat || hoveredTrampIdx != -1) && !lmbDown)));
        if (shouldBlockClicks && currentClickThrough)
        {
            screen.setClickThrough(false);
            currentClickThrough = false;
        }
        else if (!shouldBlockClicks && !currentClickThrough)
        {
            screen.setClickThrough(true);
            currentClickThrough = true;
        }
        if (!currentClickThrough)
            screen.setClickThrough(true);

        static BoxList cachedBoxes;
        static int boxCacheTimer = 0;
        if (boxCacheTimer-- <= 0 || cachedBoxes.empty())
        {
            cachedBoxes = getWindowBoxes();
            boxCacheTimer = 3; // Обновляем список окон 20 раз в секунду вместо 60
        }
        BoxList &boxes = cachedBoxes;

        // Физика клубков ниток
        if (yarnMode && !isHidden)
        {
            while (yarns.size() < cats.size())
                yarns.push_back(spawnYarnForIndex(yarns.size()));
            while (yarns.size() > cats.size())
                yarns.pop_back();
            for (size_t yi = 0; yi < yarns.size(); ++yi)
            {
                Yarn &y = yarns[yi];
                float prevYarnBottom = y.y + y.size;
                y.x += y.velX;
                y.y += y.velY;
                y.velY = std::min(18.0f, y.velY + 0.7f);
                y.velX *= 0.992f;
                if (y.x < screenL + 5.0f)
                {
                    y.x = screenL + 5.0f;
                    y.velX = std::abs(y.velX) * 0.8f;
                }
                if (y.x + y.size > screenR - 5.0f)
                {
                    y.x = (float)(screenR - y.size - 5);
                    y.velX = -std::abs(y.velX) * 0.8f;
                }
                float yarnCenterX = y.x + y.size / 2.0f, newYarnBottom = y.y + y.size;
                for (const auto &b : boxes)
                {
                    if (yarnCenterX >= b.left && yarnCenterX <= b.right && prevYarnBottom <= b.top + 14 && newYarnBottom >= b.top && y.velY >= 0)
                    {
                        if (!b.isFloor && !isWindowPhysicallyAt(b.hwnd, (int)yarnCenterX, b.top + 5))
                            continue;
                        y.y = (float)(b.top - y.size);
                        y.velY = (y.velY > 3.0f) ? -y.velY * 0.55f : 0.0f;
                        break;
                    }
                }
                for (size_t i = 0; i < cats.size(); ++i)
                {
                    if ((int)i == draggedCatIdx)
                        continue;
                    float cx = cats[i].x + catSize / 2.0f, cy = cats[i].y + catSize / 2.0f;
                    if (std::abs(cx - yarnCenterX) < (catSize + y.size) * 0.45f && std::abs(cy - (y.y + y.size / 2.0f)) < (catSize + y.size) * 0.45f)
                    {
                        y.velX = ((yarnCenterX >= cx) ? 1.0f : -1.0f) * (7.0f + (rng() % 6));
                        y.velY = -6.0f - (rng() % 5);
                        cats[i].isSleeping = false;
                        if (rng() % 4 == 0)
                            cats[i].loveTimer = 35;
                    }
                }
            }
        }

        // Перетаскивание котиков мышью
        if (!isHidden && !laserMode)
        {
            if (lmbPressed && draggedCatIdx == -1 && thiefCatIdx == -1)
            {
                for (int i = (int)cats.size() - 1; i >= 0; --i)
                {
                    if (mouse.x >= cats[i].x && mouse.x <= cats[i].x + catSize && mouse.y >= cats[i].y && mouse.y <= cats[i].y + catSize)
                    {
                        draggedCatIdx = i;
                        dragOffsetX = mouse.x - cats[i].x;
                        dragOffsetY = mouse.y - cats[i].y;
                        dragStartMouse = mouse;
                        cats[i].isClimbing = cats[i].isSurfaceClimbing = cats[i].isSleeping = cats[i].onGround = false;
                        cats[i].ledgeVaultFrames = 0;
                        break;
                    }
                }
            }
            if (draggedCatIdx >= 0 && draggedCatIdx < (int)cats.size())
            {
                Cat &dc = cats[draggedCatIdx];
                if (lmbDown)
                {
                    float newX = std::max((float)screenL, std::min((float)(screenR - catSize), mouse.x - dragOffsetX));
                    float newY = std::max((float)screenT, std::min((float)(screenB - catSize), mouse.y - dragOffsetY));
                    dc.velX = newX - dc.x;
                    dc.velY = newY - dc.y;
                    if (std::abs(dc.velX) > 1.5f)
                        dc.facingRight = (dc.velX > 0);
                    dc.x = newX;
                    dc.y = newY;
                    dc.onGround = false;
                }
                else
                {
                    if (std::abs(mouse.x - dragStartMouse.x) + std::abs(mouse.y - dragStartMouse.y) < 8)
                    {
                        dc.loveTimer = 60;
                        dc.velY = jumpPower * 0.6f;
                        dc.velX = 0.0f;
                        audio.playMeow();
                    }
                    else
                    {
                        dc.velX = std::max(-15.0f, std::min(15.0f, (float)(mouse.x - prevMouse.x) * 0.5f));
                        dc.velY = std::max(-15.0f, std::min(15.0f, (float)(mouse.y - prevMouse.y) * 0.5f));
                    }
                    draggedCatIdx = -1;
                }
            }
        }
        else
            draggedCatIdx = -1;
        if (stealCursorMode && !isHidden && followMouse && !yarnMode && !laserMode && draggedCatIdx == -1)
        {
            if (thiefCatIdx >= 0 && thiefCatIdx < (int)cats.size() && lastSetMousePos.x != -1 &&
                (std::abs(mouse.x - lastSetMousePos.x) > 45 || std::abs(mouse.y - lastSetMousePos.y) > 45))
                thiefCatIdx = -1;
            if (thiefCatIdx == -1)
            {
                for (size_t i = 0; i < cats.size(); ++i)
                {
                    if (cats[i].x > screenR - catSize)
                        continue;
                    float cx = cats[i].x + catSize / 2.0f, cy = cats[i].y + catSize / 2.0f;
                    if (std::abs(mouse.x - cx) < catSize * 0.6f && std::abs(mouse.y - cy) < catSize * 0.6f)
                    {
                        thiefCatIdx = (int)i;
                        playTimer = 90 + (rng() % 90);
                        playDir = (cx < (screenL + screenR) / 2) ? 1 : -1;
                        cats[i].loveTimer = 40;
                        cats[i].isSleeping = false;
                        break;
                    }
                }
            }
            if (thiefCatIdx >= 0 && thiefCatIdx < (int)cats.size())
            {
                Cat &thief = cats[thiefCatIdx];
                if (--playTimer <= 0 || thief.x < screenL + 40 || thief.x > screenR - catSize - 40)
                {
                    playDir = -playDir;
                    playTimer = 70 + (rng() % 90);
                    if (thief.onGround && (rng() % 2 == 0))
                    {
                        thief.velY = jumpPower * 0.85f;
                        thief.onGround = false;
                    }
                }
                int holdX = std::max(screenL + 5, std::min(screenR - 5, (int)(thief.x + (playDir > 0 ? catSize * 0.85f : catSize * 0.15f))));
                int holdY = std::max(screenT + 5, std::min(screenB - 5, (int)(thief.y + catSize * 0.55f)));
                screen.moveMouse(holdX, holdY);
                lastSetMousePos = {holdX, holdY};
                mouse = lastSetMousePos;
            }
            else
                lastSetMousePos = {-1, -1};
        }
        else
        {
            thiefCatIdx = -1;
            lastSetMousePos = {-1, -1};
        }

        for (size_t i = 0; i < cats.size(); ++i)
        {
            if ((int)i == draggedCatIdx)
                continue;
            Cat &c = cats[i];
            if (c.jumpCooldown > 0)
                c.jumpCooldown--;
            if (c.climbCooldown > 0)
                c.climbCooldown--;
            c.isClimbing = c.isSurfaceClimbing = false;
            if (!c.onGround)
                c.velX *= 0.96f;
            if (c.ledgeVaultFrames > 0)
            {
                c.ledgeVaultFrames--;
                c.x += c.facingRight ? (moveSpeed * 0.85f) : -(moveSpeed * 0.85f);
                c.y -= (sideClimbSpeed * 0.35f);
                c.velY = 0.0f;
                c.onGround = false;
                if (c.ledgeVaultFrames == 0)
                {
                    c.y = (float)(c.currentPlatform.top - catSize);
                    c.onGround = true;
                    c.climbCooldown = 12;
                }
                continue;
            }
            if (isHidden)
            {
                c.isSleeping = false;
                c.facingRight = true;
                c.velX = 8.5f * std::max(1.0f, sizeMult);
                c.x += c.velX;
                continue;
            }
            if (c.x > screenR - catSize - 25)
            {
                c.isSleeping = false;
                c.facingRight = false;
                c.velX = -std::max(6.0f, moveSpeed);
                c.x += c.velX;
                continue;
            }
            if (stealCursorMode && (int)i == thiefCatIdx)
            {
                c.isSleeping = false;
                c.facingRight = (playDir > 0);
                float step = playDir * (moveSpeed * 1.15f), nextCenterX = c.x + catSize / 2.0f + step;
                if (c.onGround && (nextCenterX < c.currentPlatform.left + 8 || nextCenterX > c.currentPlatform.right - 8))
                {
                    if (rng() % 2 == 0)
                    {
                        c.velY = jumpPower;
                        c.onGround = false;
                        c.x += step;
                        c.velX = step;
                    }
                    else
                        playDir = -playDir;
                }
                else
                {
                    c.x += step;
                    c.velX = step;
                }
                continue;
            }

            float catCenterX = c.x + catSize / 2.0f, catBottomY = c.y + catSize;
            float goalX = (float)mouse.x, goalY = (float)mouse.y;
            bool activeChase = followMouse;

            if (laserMode)
            {
                goalX = (float)laserDotX;
                goalY = (float)laserDotY;
                activeChase = true;
                c.isSleeping = false;

                float distToLaser = std::hypot(catCenterX - goalX, (c.y + catSize * 0.5f) - goalY);
                if (distToLaser < catSize * 0.85f && laserClickCooldown == 0)
                {
                    c.velY = jumpPower * 0.75f;
                    c.onGround = false;
                    laserClickCooldown = 105; // Кулдаун ~1.75 секунды

                    screen.updateLockedCursor(false, laserOriginX, laserOriginY);
                    SetCursorPos(laserDotX, laserDotY);
                    screen.mouseClick(0, 15);
                    SetCursorPos(laserOriginX, laserOriginY);
                    screen.updateLockedCursor(true, laserOriginX, laserOriginY);
                }
            }
            else if ((int)i == controlledCatIdx)
            {
                int moveDir = 0;
                if ((GetAsyncKeyState(VK_LEFT) & 0x8000) || (GetAsyncKeyState(65) & 0x8000)) moveDir -= 1;
                if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) || (GetAsyncKeyState(68) & 0x8000)) moveDir += 1;
                bool wantJump = ((GetAsyncKeyState(VK_UP) & 0x8000) != 0) || ((GetAsyncKeyState(87) & 0x8000) != 0) || ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0);
                c.isSleeping = false;
                if (moveDir != 0)
                {
                    goalX = catCenterX + (float)moveDir * (float)catSize * 2.5f;
                    goalY = catBottomY;
                    activeChase = true;
                    c.facingRight = (moveDir > 0);
                }
                else
                {
                    goalX = catCenterX;
                    goalY = catBottomY;
                    activeChase = false;
                }
                if (wantJump && c.onGround)
                {
                    c.velY = jumpPower;
                    c.onGround = false;
                }
            }
            else if (yarnMode && i < yarns.size())
            {
                goalX = yarns[i].x + yarns[i].size / 2.0f;
                goalY = yarns[i].y + yarns[i].size;
                activeChase = true;
                c.isSleeping = false;
            }
            else if (autonomousLife)
            {
                activeChase = true;
                POINT curPt{};
                GetCursorPos(&curPt);
                float curDist = std::hypot((float)curPt.x - catCenterX, (float)curPt.y - catBottomY);
                if (curDist < (float)catSize * 3.2f && (rng() % 90 == 0))
                {
                    c.isSleeping = false;
                    c.autoTargetX = (float)curPt.x;
                    c.autoDecisionTimer = 65;
                }
                if (--c.autoDecisionTimer <= 0)
                {
                    int nearestIdx = -1;
                    float nearestDist = 1e9f;
                    bool friendSleeping = false;
                    for (size_t j = 0; j < cats.size(); ++j)
                    {
                        if (j == i) continue;
                        float d = std::abs((cats[j].x + catSize * 0.5f) - catCenterX) + std::abs(cats[j].y - c.y);
                        if (d < nearestDist) { nearestDist = d; nearestIdx = (int)j; friendSleeping = cats[j].isSleeping; }
                    }
                    int action = rng() % 12;
                    if (c.onGround && (action < 2 || (friendSleeping && nearestDist < catSize * 2.2f && action < 6)))
                    {
                        c.isSleeping = true;
                        c.autoDecisionTimer = 170 + (rng() % 220);
                    }
                    else if (action < 6 && nearestIdx >= 0)
                    {
                        c.isSleeping = false;
                        Cat &fr = cats[(size_t)nearestIdx];
                        c.autoTargetX = fr.x + catSize * 0.5f;
                        c.autoDecisionTimer = 95 + (rng() % 60);
                        if (std::abs(catCenterX - c.autoTargetX) < catSize * 1.25f && std::abs(fr.y - c.y) < catSize)
                        {
                            c.loveTimer = 55;
                            fr.loveTimer = 55;
                            if (c.onGround && !fr.isSleeping && (rng() % 2 == 0)) { c.velY = jumpPower * 0.85f; c.onGround = false; }
                        }
                    }
                    else if (action < 9 && !boxes.empty())
                    {
                        c.isSleeping = false;
                        std::vector<int> roofs;
                        for (size_t bi = 0; bi < boxes.size(); ++bi)
                            if (!boxes[bi].isFloor && (boxes[bi].right - boxes[bi].left) >= catSize * 1.4f)
                                roofs.push_back((int)bi);
                        if (!roofs.empty())
                        {
                            const WindowBox &wb = boxes[(size_t)roofs[rng() % roofs.size()]];
                            c.targetRoofHwnd = wb.hwnd;
                            int span = std::max(1, (wb.right - wb.left) - catSize);
                            c.autoTargetX = (float)(wb.left + catSize * 0.5f + (rng() % span));
                            c.autoDecisionTimer = 140 + (rng() % 140);
                        }
                        else
                        {
                            c.targetRoofHwnd = nullptr;
                            c.autoTargetX = (float)(screenL + 60 + rng() % std::max(1, screen.getWidth() - 120));
                            c.autoDecisionTimer = 100 + (rng() % 140);
                        }
                    }
                    else
                    {
                        c.isSleeping = false;
                        c.targetRoofHwnd = nullptr;
                        c.autoTargetX = (float)(screenL + 60 + rng() % std::max(1, screen.getWidth() - 120));
                        c.autoDecisionTimer = 95 + (rng() % 150);
                    }
                }
                goalX = c.autoTargetX;
                goalY = catBottomY;
                if (c.targetRoofHwnd != nullptr)
                {
                    for (const auto &wb : boxes)
                    {
                        if (wb.hwnd == c.targetRoofHwnd)
                        {
                            goalY = (float)wb.top;
                            if (c.onGround && wb.top < (int)catBottomY - catSize / 2 && std::abs(catCenterX - goalX) < catSize * 2.4f)
                            {
                                c.velY = jumpPower;
                                c.onGround = false;
                            }
                            break;
                        }
                    }
                }
            }
            else if (mouseIdleFrames > cfg.sleepDelaySec * 60 && c.onGround)
                c.isSleeping = true;

            if (c.isSleeping)
            {
                c.velX = 0.0f;
                continue;
            }

            float distYToGoal = goalY - catBottomY;
            float formationOffset = (cats.size() > 1 && !yarnMode && !autonomousLife && !laserMode) ? (float(i) - float(cats.size() - 1) / 2.0f) * 4.0f : 0.0f;
            float targetX = goalX + formationOffset;
            bool headingToWall = false;

            if (activeChase && distYToGoal < -35.0f)
            {
                WindowBox *targetRoof = nullptr;
                int lowestRoofTop = -999999;
                for (auto &b : boxes)
                {
                    if (!b.isFloor && b.top < catBottomY - 15 && b.top > goalY - 10 && b.top > lowestRoofTop)
                    {
                        // Проверка видимости крыши по 3 точкам (слева, по центру, справа)
                        bool roofVisible = isWindowPhysicallyAt(b.hwnd, b.left + 12, b.top + 6) ||
                                           isWindowPhysicallyAt(b.hwnd, (b.left + b.right) / 2, b.top + 6) ||
                                           isWindowPhysicallyAt(b.hwnd, b.right - 12, b.top + 6);
                        if (roofVisible)
                        {
                            lowestRoofTop = b.top;
                            targetRoof = &b;
                        }
                    }
                }
                if (targetRoof != nullptr)
                {
                    headingToWall = true;
                    int leftWall = std::max(screenL + 5, targetRoof->left), rightWall = std::min(screenR - 5, targetRoof->right);
                    float distToLeft = std::abs(catCenterX - leftWall), distToRight = std::abs(catCenterX - rightWall), heightToClimb = catBottomY - targetRoof->top;
                    if (c.targetRoofHwnd != targetRoof->hwnd)
                    {
                        c.targetRoofHwnd = targetRoof->hwnd;
                        c.chosenWallSide = 0;
                    }
                    bool canClimbLeft = (targetRoof->left >= screenL + 15), canClimbRight = (targetRoof->right <= screenR - 15);
                    float timeViaLeft = canClimbLeft ? ((distToLeft + std::abs(goalX - leftWall)) / moveSpeed + heightToClimb / sideClimbSpeed) : 999999.0f;
                    float timeViaRight = canClimbRight ? ((distToRight + std::abs(goalX - rightWall)) / moveSpeed + heightToClimb / sideClimbSpeed) : 999999.0f;
                    float bestSideTime = std::min(timeViaLeft, timeViaRight);
                    float timeViaSurface = allowSurfaceClimb ? (std::abs(goalX - catCenterX) / moveSpeed + heightToClimb / surfaceClimbSpeed) : 999999.0f;
                    if (c.chosenWallSide == 2 && !allowSurfaceClimb)
                        c.chosenWallSide = 0;
                    if (c.chosenWallSide == 0)
                        c.chosenWallSide = (allowSurfaceClimb && timeViaSurface < bestSideTime * 0.85f) ? 2 : ((timeViaLeft < timeViaRight) ? -1 : 1);
                    else if (c.chosenWallSide != 2)
                    {
                        if (canClimbLeft && !canClimbRight)
                            c.chosenWallSide = -1;
                        else if (canClimbRight && !canClimbLeft)
                            c.chosenWallSide = 1;
                        else if (c.chosenWallSide == -1 && distToRight + 80.0f < distToLeft)
                            c.chosenWallSide = 1;
                        else if (c.chosenWallSide == 1 && distToLeft + 80.0f < distToRight)
                            c.chosenWallSide = -1;
                    }
                    if (c.chosenWallSide == -1)
                        targetX = (float)(leftWall + 4.0f);
                    else if (c.chosenWallSide == 1)
                        targetX = (float)(rightWall - 4.0f);
                    else
                        targetX = goalX + formationOffset;
                }
                else
                {
                    c.chosenWallSide = 0;
                    c.targetRoofHwnd = nullptr;
                }
            }
            else
            {
                c.chosenWallSide = 0;
                c.targetRoofHwnd = nullptr;
            }
            float distX = targetX - catCenterX, stopRadius = std::max(12.0f, moveSpeed * 1.5f);
            if (activeChase)
            {
                WindowBox *wallBox = nullptr;
                bool wallOnRight = false, climbingSurfaceNow = false;
                if (c.climbCooldown == 0)
                {
                    for (auto &b : boxes)
                    {
                        if (b.isFloor)
                            continue;
                        if (catBottomY > b.top + 6 && c.y < b.bottom - 4)
                        {
                            float grabRange = !c.onGround ? (moveSpeed + 16.0f) : (moveSpeed + 10.0f);
                            int checkY = std::max(b.top + 4, std::min(b.bottom - 4, (int)(c.y + catSize / 2)));
                            if (distX > 2.0f && catCenterX <= b.left + 6 && std::abs((c.x + catSize) - b.left) <= grabRange && isWindowPhysicallyAt(b.hwnd, b.left + 4, checkY))
                            {
                                wallBox = &b;
                                wallOnRight = true;
                                break;
                            }
                            if (distX < -2.0f && catCenterX >= b.right - 6 && std::abs(c.x - b.right) <= grabRange && isWindowPhysicallyAt(b.hwnd, b.right - 4, checkY))
                            {
                                wallBox = &b;
                                wallOnRight = false;
                                break;
                            }
                        }
                    }
                    bool wantSurfaceUp = (distYToGoal < -25.0f && (c.chosenWallSide == 2 || std::abs(distX) <= stopRadius * 1.5f));
                    bool wantSurfaceDown = (c.onGround && !c.currentPlatform.isFloor && goalY > c.currentPlatform.top + 25.0f && goalX >= c.currentPlatform.left + 8 && goalX <= c.currentPlatform.right - 8);
                    bool holdingWindow = (!c.onGround && c.velY >= 0.0f && goalY < c.currentPlatform.top - 10.0f);
                    if (wallBox == nullptr && allowSurfaceClimb && (wantSurfaceUp || wantSurfaceDown || holdingWindow))
                    {
                        for (auto &b : boxes)
                        {
                            if (!b.isFloor && catCenterX > b.left + 8 && catCenterX < b.right - 8 && catBottomY >= b.top - 4 && c.y < b.bottom + 10 && goalY <= b.bottom - 5)
                            {
                                int checkY = std::max(b.top + 4, std::min(b.bottom - 4, (int)(c.y + catSize / 2)));
                                if (isWindowPhysicallyAt(b.hwnd, (int)catCenterX, checkY))
                                {
                                    wallBox = &b;
                                    climbingSurfaceNow = true;
                                    if (wantSurfaceDown && c.onGround)
                                    {
                                        c.y = (float)(b.top - catSize + 10);
                                        c.onGround = false;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                }
                if (wallBox != nullptr)
                {
                    if (climbingSurfaceNow)
                    {
                        bool wantLeaveSide = (goalX < wallBox->left - 15.0f) || (goalX > wallBox->right + 15.0f);
                        if (goalY > catBottomY + 45.0f)
                        {
                            c.isClimbing = c.isSurfaceClimbing = false;
                            c.climbCooldown = 25;
                            c.chosenWallSide = 0;
                        }
                        else
                        {
                            c.onGround = false;
                            c.velY = 0.0f;
                            float vertDiff = std::max((float)wallBox->top - catSize, goalY - catSize * 0.5f) - c.y;
                            float horizDiff = (goalX + formationOffset) - catCenterX;
                            bool moved = false;
                            if (std::abs(vertDiff) > 6.0f)
                            {
                                c.y += (vertDiff > 0 ? 1.0f : -1.0f) * std::min(surfaceClimbSpeed, std::abs(vertDiff) * 0.4f);
                                moved = true;
                            }
                            if (std::abs(horizDiff) > 8.0f)
                            {
                                c.facingRight = (horizDiff > 0);
                                float hStep = (horizDiff > 0 ? 1.0f : -1.0f) * std::min(surfaceClimbSpeed * 1.1f, std::abs(horizDiff) * 0.4f);
                                c.x = wantLeaveSide ? (c.x + hStep) : std::max((float)wallBox->left, std::min((float)(wallBox->right - catSize), c.x + hStep));
                                c.velX = hStep;
                                moved = true;
                            }
                            else
                                c.velX = 0.0f;
                            c.isClimbing = c.isSurfaceClimbing = moved;
                            if (c.y + catSize <= wallBox->top + 10)
                            {
                                c.y = (float)(wallBox->top - catSize);
                                c.onGround = true;
                                c.isClimbing = c.isSurfaceClimbing = false;
                                c.currentPlatform = *wallBox;
                                c.climbCooldown = 15;
                                c.chosenWallSide = 0;
                            }
                        }
                    }
                    else
                    {
                        c.facingRight = wallOnRight;
                        if (goalY <= wallBox->top + 30 || !c.onGround)
                        {
                            c.isClimbing = true;
                            c.isSurfaceClimbing = false;
                            c.onGround = false;
                            c.velY = c.velX = 0.0f;
                            c.y -= sideClimbSpeed;
                            float targetWallX = wallOnRight ? (float)(wallBox->left - catSize) : (float)wallBox->right;
                            c.x += (targetWallX - c.x) * 0.45f;
                            if (c.y + catSize <= wallBox->top + 10)
                            {
                                c.isClimbing = false;
                                c.currentPlatform = *wallBox;
                                c.ledgeVaultFrames = 6;
                                c.chosenWallSide = 0;
                            }
                        }
                        else
                            c.velX *= 0.6f;
                    }
                }
                else
                {
                    float desiredVelX = (std::abs(distX) > stopRadius) ? ((distX > 0 ? 1.0f : -1.0f) * moveSpeed * std::max(0.25f, std::min(1.0f, (std::abs(distX) - stopRadius) / 40.0f))) : 0.0f;
                    c.velX += (desiredVelX - c.velX) * (c.onGround ? 0.45f : 0.18f);
                    if (std::abs(c.velX) < 0.15f)
                        c.velX = 0.0f;
                    if (std::abs(c.velX) > 0.3f)
                    {
                        c.facingRight = (c.velX > 0);
                        float nextCenterX = catCenterX + c.velX;
                        bool atEdge = !isHidden && ((nextCenterX < c.currentPlatform.left + 2) || (nextCenterX > c.currentPlatform.right - 2));
                        if (c.onGround && atEdge)
                        {
                            if (headingToWall && c.jumpCooldown == 0)
                            {
                                c.velY = jumpPower;
                                c.velX *= 1.15f;
                                c.onGround = false;
                                c.jumpCooldown = 20;
                                c.x += c.velX;
                            }
                            else if (distYToGoal > 45.0f)
                            {
                                c.x += c.velX;
                                c.onGround = false;
                            }
                            else
                                c.velX = 0.0f;
                        }
                        else if (c.onGround)
                            c.x += c.velX;
                    }
                    else if (distYToGoal < -40.0f * sizeMult && distYToGoal > -140.0f * sizeMult && c.onGround && c.jumpCooldown == 0)
                    {
                        c.velY = jumpPower * 1.15f;
                        c.onGround = false;
                        c.jumpCooldown = 25;
                    }
                }
            }
            else
            {
                c.velX *= 0.6f;
                if (std::abs(c.velX) < 0.15f)
                    c.velX = 0.0f;
            }
        }

        // Горизонтальные коллизии между котами (только если включено enableCatCollisions)
        if (!isHidden && enableCatCollisions && cats.size() > 1)
        {
            float minSep = catSize * 0.78f;
            for (int iter = 0; iter < 3; ++iter)
            {
                for (size_t i = 0; i < cats.size(); ++i)
                {
                    if ((int)i == draggedCatIdx || cats[i].isSleeping)
                        continue;
                    for (size_t j = i + 1; j < cats.size(); ++j)
                    {
                        if ((int)j == draggedCatIdx || cats[j].isSleeping || cats[i].ledgeVaultFrames > 0 || cats[j].ledgeVaultFrames > 0)
                            continue;
                        if (cats[i].x > screenR - catSize || cats[j].x > screenR - catSize)
                            continue;
                        if (std::abs(cats[i].y - cats[j].y) < catSize * 0.65f)
                        {
                            float dx = cats[j].x - cats[i].x, absDx = std::abs(dx);
                            if (absDx < minSep)
                            {
                                float overlap = (minSep - absDx) * 0.5f, dir = (dx >= 0.0f) ? 1.0f : -1.0f;
                                cats[i].x = std::max((float)screenL, std::min((float)(screenR - catSize), cats[i].x - dir * overlap));
                                cats[j].x = std::max((float)screenL, std::min((float)(screenR - catSize), cats[j].x + dir * overlap));
                            }
                        }
                    }
                }
            }
        }
        for (size_t i = 0; i < cats.size(); ++i)
        {
            if ((int)i == draggedCatIdx)
                continue;
            Cat &c = cats[i];
            if (c.ledgeVaultFrames > 0)
                continue;
            float prevBottomY = c.y + catSize, catCenterX = c.x + catSize / 2.0f;
            if (!c.onGround && !c.isClimbing)
            {
                c.x = std::max((float)screenL, std::min((float)(screenR - catSize), c.x + c.velX));
                c.y += c.velY;
                c.velY = std::min(20.0f, c.velY + 0.85f);
            }
            else if (c.onGround)
            {
                bool stillSupported = false;
                for (const auto &b : boxes)
                {
                    if (std::abs(b.top - prevBottomY) <= 8 && catCenterX >= b.left - 4 && catCenterX <= b.right + 4 && (b.isFloor || isWindowPhysicallyAt(b.hwnd, (int)catCenterX, b.top + 5)))
                    {
                        c.currentPlatform = b;
                        c.y = (float)(b.top - catSize);
                        stillSupported = true;
                        break;
                    }
                }
                if (!stillSupported && enableCatCollisions)
                {
                    for (size_t j = 0; j < cats.size(); ++j)
                    {
                        if (i == j || (int)j == draggedCatIdx)
                            continue;
                        float otherHeadY = cats[j].y + catSize * 0.25f;
                        if (std::abs(otherHeadY - prevBottomY) <= 10 && std::abs(catCenterX - (cats[j].x + catSize / 2.0f)) <= catSize * 0.65f)
                        {
                            c.y = otherHeadY - catSize;
                            c.currentPlatform = {nullptr, (int)cats[j].x, (int)(cats[j].x + catSize), (int)otherHeadY, (int)(cats[j].y + catSize), false};
                            stillSupported = true;
                            break;
                        }
                    }
                }
                if (!stillSupported)
                {
                    c.onGround = false;
                    c.velY = 1.0f;
                }
            }
            if (!c.onGround && !c.isClimbing && c.velY >= 0)
            {
                float newBottomY = c.y + catSize, bestTop = 999999.0f;
                WindowBox landedBox = c.currentPlatform;
                bool landed = false;
                for (const auto &b : boxes)
                {
                    if (c.x + catSize * 0.7f >= b.left && c.x + catSize * 0.3f <= b.right && prevBottomY <= b.top + 16 && newBottomY >= b.top)
                    {
                        if (!b.isFloor && !isWindowPhysicallyAt(b.hwnd, (int)catCenterX, b.top + 5))
                            continue;
                        if (!b.isFloor && !isHidden && followMouse && !autonomousLife && !laserMode && mouse.y > b.top + 45 && std::abs(b.top - c.currentPlatform.top) > 10)
                            continue;
                        if (b.top < bestTop)
                        {
                            bestTop = (float)b.top;
                            landedBox = b;
                            landed = true;
                        }
                    }
                }
                if (!isHidden && enableCatCollisions)
                {
                    for (size_t j = 0; j < cats.size(); ++j)
                    {
                        if (i == j || (int)j == draggedCatIdx)
                            continue;
                        float otherHeadY = cats[j].y + catSize * 0.25f;
                        if (std::abs(catCenterX - (cats[j].x + catSize / 2.0f)) <= catSize * 0.6f && prevBottomY <= otherHeadY + 14 && newBottomY >= otherHeadY && otherHeadY < bestTop)
                        {
                            bestTop = otherHeadY;
                            landedBox = {nullptr, (int)cats[j].x, (int)(cats[j].x + catSize), (int)otherHeadY, (int)(cats[j].y + catSize), false};
                            landed = true;
                        }
                    }
                }
                if (landed)
                {
                    c.y = bestTop - catSize;
                    c.velY = c.velX = 0.0f;
                    c.onGround = true;
                    c.currentPlatform = landedBox;
                }
            }
        }

        // Физика и перетаскивание нескольких батутов
        if (trampolineMode && !isHidden && !laserMode)
        {
            if (lmbPressed && hoveredTrampIdx != -1 && draggedCatIdx == -1)
            {
                draggedTrampIdx = hoveredTrampIdx;
                trampDragOffX = mouse.x - trampolines[draggedTrampIdx].x;
                trampDragOffY = mouse.y - trampolines[draggedTrampIdx].y;
            }
            if (draggedTrampIdx != -1)
            {
                if (lmbDown && draggedTrampIdx < (int)trampolines.size())
                {
                    trampolines[draggedTrampIdx].x = std::max((float)screenL, std::min((float)(screenR - trampSize), mouse.x - trampDragOffX));
                    trampolines[draggedTrampIdx].y = std::max((float)screenT, std::min((float)(screenB - trampSize), mouse.y - trampDragOffY));
                    trampolines[draggedTrampIdx].velY = 0.0f;
                }
                else
                {
                    draggedTrampIdx = -1;
                }
            }
        }
        else
        {
            draggedTrampIdx = -1;
        }

        if (trampolineMode && !isHidden)
        {
            for (int ti = 0; ti < (int)trampolines.size(); ++ti)
            {
                TrampolineItem &tr = trampolines[ti];
                float prevTrampBottom = tr.y + trampSize;
                if (ti != draggedTrampIdx)
                {
                    tr.y += tr.velY;
                    tr.velY = std::min(18.0f, tr.velY + 0.8f);
                }

                for (const auto &b : boxes)
                {
                    float tCenterX = tr.x + trampSize * 0.5f;
                    if (tCenterX >= b.left && tCenterX <= b.right && prevTrampBottom <= b.top + 14 && (tr.y + trampSize) >= b.top && tr.velY >= 0)
                    {
                        if (!b.isFloor && !isWindowPhysicallyAt(b.hwnd, (int)tCenterX, b.top + 5))
                            continue;
                        tr.y = (float)(b.top - trampSize);
                        tr.velY = 0.0f;
                        break;
                    }
                }
                if (tr.bounceAnim > 0)
                    tr.bounceAnim--;

                for (size_t i = 0; i < cats.size(); ++i)
                {
                    if ((int)i == draggedCatIdx)
                        continue;
                    Cat &c = cats[i];
                    float cCenterX = c.x + catSize * 0.5f;
                    float cBottom = c.y + catSize;
                    float padTop = tr.y + trampSize * 0.55f;

                    if (c.velY >= 0.0f && cCenterX >= tr.x && cCenterX <= tr.x + trampSize &&
                        cBottom >= padTop - 6.0f && cBottom <= tr.y + trampSize + 6.0f)
                    {
                        c.y = padTop - catSize;
                        c.velY = jumpPower * 1.85f;
                        c.onGround = false;
                        c.isSleeping = false;
                        c.loveTimer = 45;
                        tr.bounceAnim = 10;
                        audio.playJump();
                    }
                }
            }
        }

        // Реакция на системную музыку (WASAPI Loopback — синхронный танец в бит)
        float beat = audio.getBeatLevel();
        static float prevBeat = 0.0f;
        static int beatJumpCooldown = 0;
        if (beatJumpCooldown > 0)
            beatJumpCooldown--;

        bool isBeatPeak = (beat > 0.12f && beat > prevBeat + 0.025f && beatJumpCooldown == 0);
        if (isBeatPeak)
            beatJumpCooldown = 16;
        prevBeat = beat;

        if (musicReaction && !isHidden && beat > 0.03f)
        {
            mouseIdleFrames = 0; // Не даём котикам засыпать, пока играет музыка
            for (size_t i = 0; i < cats.size(); ++i)
            {
                if ((int)i == draggedCatIdx)
                    continue;
                Cat &c = cats[i];
                c.isSleeping = false;
                // Подпрыгиваем в такт только когда котик стоит на месте (не мешаем бегу за мышкой)
                if (c.onGround && isBeatPeak && std::abs(c.velX) < 1.2f)
                {
                    c.velY = jumpPower * std::max(0.42f, std::min(0.90f, beat * 1.10f));
                    c.onGround = false;
                }
            }
        }

        if (!currentClickThrough)
            screen.setClickThrough(false);
        screen.clear();

        if (!isHidden)
        {
            // Первый слой — цикл дня и ночи со светилами (до котов)
            effects.drawDayNightLayer(screen, 0, 0, primW, primH);
            effects.updateAndDraw(screen, boxes, cats, catSize, jumpPower, animTimer, (float)(mouse.x - prevMouse.x), rng, isWindowPhysicallyAt);
        }

        const CatSkinSet &activeSkin = getSkinSet(currentSkinIdx);
        if (yarnMode && !isHidden)
        {
            CatPalette defaultYarnPal = {"Default", {240, 45, 75}, {255, 255, 255}, {255, 255, 255}};
            for (size_t yi = 0; yi < yarns.size(); ++yi)
            {
                const Yarn &y = yarns[yi];
                const CatPalette &pal = cats.empty() ? defaultYarnPal : cats[yi % cats.size()].palette;
                drawCatSprite(screen, (int)y.x, (int)y.y, std::max(2, y.size / 8), ((int)(y.x / 10) % 2 == 0), CatSprites::YarnBall, pal, 255);
            }
        }

        if (trampolineMode && !isHidden)
        {
            CatPalette trampPal = {"Trampoline", {60, 170, 255}, {255, 255, 255}, {180, 190, 205}};
            for (const auto &tr : trampolines)
            {
                int squashY = (tr.bounceAnim > 0) ? (trampolineScale * 2) : 0;
                drawCatSprite(screen, (int)tr.x, (int)tr.y + squashY, trampolineScale, false, CatSprites::Trampoline, trampPal, 255);
            }
        }

        for (size_t i = 0; i < cats.size(); ++i)
        {
            Cat &c = cats[i];
            int localAnim = animTimer + c.animOffset;
            bool movingVisual = (std::abs(c.velX) > 0.35f);
            const Sprite *currentSprite = activeSkin.Idle;
            if ((int)i == draggedCatIdx)
                currentSprite = activeSkin.Grabbed;
            else if (c.isSleeping)
                currentSprite = activeSkin.Sleep;
            else if (c.isClimbing || c.ledgeVaultFrames > 0)
                currentSprite = ((localAnim / (c.isSurfaceClimbing ? 9 : 5)) % 2 == 0) ? activeSkin.Climb1 : activeSkin.Climb2;
            else if (!c.onGround)
                currentSprite = (c.velY < 0) ? activeSkin.Jump : activeSkin.Fall;
            else if (movingVisual && (localAnim / 6) % 2 == 0)
                currentSprite = activeSkin.Walk;
            else if (!movingVisual && (localAnim % 180) < 10)
                currentSprite = activeSkin.Blink;

            float minScreenX = (float)screenL;
            float maxScreenX = (float)(screenL + std::max(0, screen.getWidth() - catSize));
            if (c.x <= minScreenX) { c.x = minScreenX; if (c.velX < 0.0f) c.velX = 0.0f; c.autoTargetX = std::max(c.autoTargetX, minScreenX + catSize * 0.5f); }
            if (c.x >= maxScreenX) { c.x = maxScreenX; if (c.velX > 0.0f) c.velX = 0.0f; c.autoTargetX = std::min(c.autoTargetX, maxScreenX + catSize * 0.5f); }
            if (c.onGround && c.velY > 0.0f && c.velY < 2.2f) c.velY = 0.0f;
            drawCatSprite(screen, (int)c.x, (int)c.y, scale, !c.facingRight, *currentSprite, c.palette, (uint8_t)catAlpha);
            if ((int)i == controlledCatIdx)
            {
                int mx = (int)c.x + catSize / 2;
                int my = (int)c.y - std::max(6, scale * 2);
                screen.drawRect(mx - 5, my - 4, 10, 3, 255, 215, 70, true, 240);
                screen.drawRect(mx - 3, my - 1, 6, 3, 255, 215, 70, true, 240);
                screen.drawRect(mx - 1, my + 2, 2, 2, 255, 215, 70, true, 240);
            }

            if (musicReaction && beat > 0.03f && !isHidden)
            {
                static const char *noteSprite[8] = {
                    "...WW...",
                    "...WWW..",
                    "...W.WW.",
                    "...W..W.",
                    ".WWW....",
                    "WWWW....",
                    "WWWW....",
                    ".WW....."};

                // Цвет ноты зависит от громкости beat (0.0 -> голубой, 0.5 -> зелёно-жёлтый, 1.0 -> ярко-розовый/красный)
                uint8_t nr = (uint8_t)std::min(255, (int)(80 + beat * 175));
                uint8_t ng = (uint8_t)std::max(60, (int)(230 - std::abs(beat - 0.45f) * 260));
                uint8_t nb = (uint8_t)std::max(60, (int)(255 - beat * 195));

                int pSize = std::max(2, scale / 2);
                int floatY = (int)(beat * 10.0f) + ((localAnim / 6) % 3);
                int nx = (int)(c.x + catSize * 0.35f);
                int ny = (int)(c.y - pSize * 9 - floatY);

                for (int r = 0; r < 8; ++r)
                {
                    for (int col = 0; col < 8; ++col)
                    {
                        if (noteSprite[r][col] == 'W')
                            screen.drawRect(nx + col * pSize, ny + r * pSize, pSize, pSize, nr, ng, nb, true, 240);
                    }
                }
            }

            if (c.isSleeping && !isHidden)
            {
                int zPhase = (localAnim / 25) % 3;
                std::string zText = (zPhase == 0) ? "z" : (zPhase == 1 ? "zZ" : "zZz");
                screen.drawText((int)(c.x + catSize * 0.65f), (int)(c.y + catSize * 0.25f) - (localAnim % 25) / 2, zText, 180, 210, 255, std::max(12, scale * 3), (uint8_t)catAlpha);
            }
            if (c.loveTimer > 0 && !isHidden)
            {
                c.loveTimer--;
                drawCatSprite(screen, (int)c.x + (5 * scale), (int)c.y - (8 * scale) - (60 - c.loveTimer) / 2, std::max(2, scale - 1), false, CatSprites::Heart, c.palette, (uint8_t)catAlpha);
            }
        }

        // Отрисовка лазерной указки поверх котов
        if (laserMode && !isHidden)
        {
            screen.drawLine(laserOriginX, laserOriginY, laserDotX, laserDotY, 255, 35, 35, 130);
            screen.drawCircle(laserDotX, laserDotY, 9, 255, 40, 40, true, 75);
            screen.drawCircle(laserDotX, laserDotY, 4, 255, 230, 230, true, 245);
        }

        if (!isHidden && showHud)
        {
            std::string hud = std::string(AppMeta::FullTitle) + " | Skin: " + activeSkin.skinName +
                              " | FX: " + effects.getModeName() +
                              " | Laser: " + (laserMode ? "ON" : "OFF") +
                              " | Collisions: " + (enableCatCollisions ? "ON" : "OFF") +
                              " | Tray LMB: Settings";
            screen.drawText(15, primFloorY - 28, hud, 210, 215, 230, 14, 190);
        }

        screen.present();
        prevMouse = mouse;
    }

    Shell_NotifyIconA(NIM_DELETE, &nid);
    DestroyWindow(trayHwnd);
    if (hSingleMutex)
    {
        ReleaseMutex(hSingleMutex);
        CloseHandle(hSingleMutex);
    }
    return 0;
}
