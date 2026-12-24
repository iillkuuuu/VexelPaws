#pragma once
#include "../src/AppMeta.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <string>
#include <vector>
#include <cstdio>

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#endif

struct HotkeyBind
{
    int vk = 0;
    bool ctrl = true;
    bool alt = true;
    bool shift = false;
    bool requireA = true;
};

enum HotkeyAction
{
    HK_STEAL = 0,
    HK_YARN,
    HK_AUTO,
    HK_CLAWS,
    HK_SKIN,
    HK_EFFECT,
    HK_LASER,
    HK_COLLISION,
    HK_CAPTURE,
    HK_HIDE,
    HK_SIT,
    HK_HUD,
    HK_ADD_CAT,
    HK_REM_CAT,
    HK_SCALE_UP,
    HK_SCALE_DOWN,
    HK_MUSIC,
    HK_TRAMPOLINE,
    HK_SOUND,
    HK_EXIT,
    HK_COUNT
};

struct AppSettings
{
    int catCount = 1;
    int scale = 4;
    int catAlpha = 255;
    int skinIndex = 0;
    int effectMode = 0;
    int snowSize = 1; // Размер снежинок (1..6x)

    bool stealCursorMode = false;
    bool yarnMode = false;
    bool autonomousLife = false;
    bool allowSurfaceClimb = true;
    bool enableCatCollisions = true;
    bool laserMode = false;

    bool dayNightEnabled = false;
    int dayNightSpeed = 10; // 1..50 (делится на 10.0f)
    bool showCelestials = true;

    int sleepDelaySec = 5; // Задержка до сна (1..60 сек)
    int themeMode = 0;     // 0 = Как в системе, 1 = Светлая, 2 = Тёмная

    bool musicReaction = false;
    bool trampolineMode = false;
    int trampolineCount = 1; // Количество батутов (1..10)
    int trampolineScale = 4; // Размер батутов (2..10x)
    bool catSounds = true;

    bool autoStart = false;
    bool autoUpdate = false;
    bool captureVisible = false;
    bool showHud = true;

    HotkeyBind keys[HK_COUNT];

    void resetDefaultHotkeys()
    {
        int defaultVks[HK_COUNT] = {
            '1', '2', '3', '4', '5', '6', '7', '8', '9',
            'E', 'S', 'H', VK_RIGHT, VK_LEFT, VK_UP, VK_DOWN,
            'M', 'T', 'V', VK_END};
        for (int i = 0; i < HK_COUNT; ++i)
        {
            keys[i] = {defaultVks[i], true, true, false, true};
        }
    }

    AppSettings()
    {
        resetDefaultHotkeys();
    }
};
namespace SettingsUI
{
    constexpr int ID_BTN_RESET_ALL = 4012;
    inline HWND g_hPreviewBox = NULL;
    inline void recreateSettingsPreview(HWND parent, HINSTANCE hInst) {
        if (g_hPreviewBox && IsWindow(g_hPreviewBox)) { DestroyWindow(g_hPreviewBox); g_hPreviewBox = NULL; }
        g_hPreviewBox = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 768, 36, 194, 126, parent, (HMENU)(INT_PTR)4099, hInst, NULL);
        RECT pr{760, 30, 970, 290};
        InvalidateRect(parent, &pr, TRUE);
        UpdateWindow(parent);
    }
    inline void drawSettingsPreview(HDC hdc, int skinIdx, int effIdx, bool dark) {
        RECT rc{768, 36, 962, 162};
        HBRUSH bg = CreateSolidBrush(dark ? RGB(26, 28, 36) : RGB(236, 240, 248));
        FillRect(hdc, &rc, bg); DeleteObject(bg);
        HPEN pen = CreatePen(PS_SOLID, 1, dark ? RGB(74, 82, 104) : RGB(180, 188, 204));
        HGDIOBJ op = SelectObject(hdc, pen), ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
        SelectObject(hdc, ob); SelectObject(hdc, op); DeleteObject(pen);
        auto fill = [&](int x, int y, int w, int h, COLORREF c) { RECT r{x, y, x + w, y + h}; HBRUSH b = CreateSolidBrush(c); FillRect(hdc, &r, b); DeleteObject(b); };
        if (effIdx == 1 || effIdx == 3) { for (int i = 0; i < 14; ++i) fill(rc.left + 8 + ((i * 37) % 174), rc.top + 8 + ((i * 23) % 86), 4, 4, RGB(246, 250, 255)); if (effIdx == 3) fill(rc.left + 1, rc.bottom - 12, 192, 11, RGB(242, 246, 255)); }
        else if (effIdx == 2) { COLORREF cols[4] = {RGB(255, 92, 132), RGB(82, 212, 255), RGB(255, 224, 72), RGB(122, 242, 148)}; for (int i = 0; i < 16; ++i) fill(rc.left + 8 + ((i * 29) % 174), rc.top + 8 + ((i * 19) % 86), 5, 5, cols[i % 4]); }
        else if (effIdx == 4) { for (int i = 0; i < 14; ++i) fill(rc.left + 8 + ((i * 31) % 174), rc.top + 8 + ((i * 21) % 86), 5, 4, (i % 2 == 0) ? RGB(255, 183, 197) : RGB(255, 209, 220)); }
        else if (effIdx == 5) { for (int i = 0; i < 12; ++i) fill(rc.left + 10 + ((i * 41) % 170), rc.top + 10 + ((i * 27) % 82), 4, 4, (i % 2 == 0) ? RGB(255, 240, 110) : RGB(195, 255, 115)); }
        int ox = rc.left + 65, oy = rc.top + 36, u = 2;
        COLORREF body = RGB(238, 148, 66), shade = RGB(214, 124, 42), eye = RGB(18, 22, 28);
        if (skinIdx != 8 && skinIdx != 6 && skinIdx != 1) { fill(ox + 4 * u, oy + 6 * u, 5 * u, 4 * u, body); fill(ox + 5 * u, oy + 7 * u, 3 * u, 3 * u, RGB(240, 152, 178)); fill(ox + 19 * u, oy + 6 * u, 5 * u, 4 * u, body); fill(ox + 20 * u, oy + 7 * u, 3 * u, 3 * u, RGB(240, 152, 178)); }
        fill(ox + 4 * u, oy + 10 * u, 20 * u, 16 * u, body); fill(ox + 4 * u, oy + 23 * u, 20 * u, 3 * u, shade);
        fill(ox + 7 * u, oy + 16 * u, 4 * u, 4 * u, eye); fill(ox + 17 * u, oy + 16 * u, 4 * u, 4 * u, eye);
        fill(ox + 10 * u, oy + 20 * u, 8 * u, u, RGB(255, 240, 215)); fill(ox + 13 * u, oy + 20 * u, 2 * u, u, RGB(244, 148, 174));
        fill(ox + 5 * u, oy + 26 * u, 4 * u, 6 * u, body); fill(ox + 12 * u, oy + 26 * u, 4 * u, 6 * u, body); fill(ox + 19 * u, oy + 26 * u, 4 * u, 6 * u, body);
        fill(ox + 25 * u, oy + 21 * u, 4 * u, 2 * u, body); fill(ox + 28 * u, oy + 19 * u, 3 * u, 2 * u, body);
        if (skinIdx == 99) fill(ox + 7 * u, oy + 4 * u, 14 * u, 3 * u, RGB(248, 204, 56));
        else if (skinIdx == 2) fill(ox + 6 * u, oy + 16 * u, 16 * u, 4 * u, RGB(34, 226, 248));
        else if (skinIdx == 3) { fill(ox + 1 * u, oy + 13 * u, 26 * u, 2 * u, RGB(204, 28, 34)); fill(ox + 11 * u, oy + 12 * u, 6 * u, 3 * u, RGB(204, 212, 224)); }
        else if (skinIdx == 4) { fill(ox + 4 * u, oy + 14 * u, 3 * u, 2 * u, RGB(190, 100, 18)); fill(ox + 4 * u, oy + 18 * u, 4 * u, 2 * u, RGB(190, 100, 18)); fill(ox + 20 * u, oy + 14 * u, 4 * u, 2 * u, RGB(190, 100, 18)); fill(ox + 21 * u, oy + 18 * u, 3 * u, 2 * u, RGB(190, 100, 18)); fill(ox + 26 * u, oy + 21 * u, 2 * u, 2 * u, RGB(190, 100, 18)); fill(ox + 10 * u, oy + 22 * u, 8 * u, 4 * u, RGB(255, 240, 215)); fill(ox + 4 * u, oy + 21 * u, 20 * u, 2 * u, RGB(168, 48, 52)); fill(ox + 13 * u, oy + 22 * u, 2 * u, 2 * u, RGB(248, 204, 56)); }
        else if (skinIdx == 5) { fill(ox + 3 * u, oy + 9 * u, 22 * u, u, RGB(232, 238, 248)); fill(ox + 3 * u, oy + 10 * u, u, 11 * u, RGB(232, 238, 248)); fill(ox + 24 * u, oy + 10 * u, u, 11 * u, RGB(232, 238, 248)); }
        else if (skinIdx == 6) { fill(ox + 1 * u, oy + 9 * u, 26 * u, 2 * u, RGB(86, 56, 182)); fill(ox + 6 * u, oy + 5 * u, 16 * u, 4 * u, RGB(98, 66, 204)); }
        else if (skinIdx == 7) { fill(ox + 4 * u, oy + 8 * u, 20 * u, 3 * u, RGB(184, 32, 42)); fill(ox + 7 * u, oy + 16 * u, 5 * u, 4 * u, eye); }
        else if (skinIdx == 8 || skinIdx == 1) { fill(ox + 4 * u, oy + 6 * u, 20 * u, 3 * u, RGB(204, 28, 34)); fill(ox + 19 * u, oy + 4 * u, 6 * u, 2 * u, RGB(204, 28, 34)); fill(ox + 24 * u, oy + 4 * u, 3 * u, 3 * u, RGB(248, 248, 252)); fill(ox + 4 * u, oy + 9 * u, 20 * u, 2 * u, RGB(248, 248, 252)); fill(ox + 3 * u, oy + 21 * u, 22 * u, 3 * u, RGB(204, 28, 34)); fill(ox + 19 * u, oy + 22 * u, u, u, RGB(248, 248, 252)); fill(ox + 18 * u, oy + 24 * u, 4 * u, 5 * u, RGB(204, 28, 34)); fill(ox + 18 * u, oy + 29 * u, 4 * u, 2 * u, RGB(248, 248, 252)); }
        else if (skinIdx == 9) { fill(ox + 9 * u, oy + 4 * u, 10 * u, 2 * u, RGB(246, 86, 158)); fill(ox + 11 * u, oy + 2 * u, 6 * u, 2 * u, RGB(72, 218, 252)); }
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, dark ? RGB(214, 220, 232) : RGB(36, 40, 48));
        SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
        RECT tr{rc.left, rc.bottom + 14, rc.right, rc.bottom + 120};
        DrawTextA(hdc, "Управление котиком:\nПКМ - выбрать / отпустить\nA/D или стрелки - шаг\nW / Up / Space - прыжок\nЛКМ - перетащить", -1, &tr, DT_LEFT | DT_WORDBREAK);
    }
    constexpr int ID_TAB_MAIN = 4020;
    constexpr int ID_BTN_MORE = 4021;
    struct TabItemInfo { HWND hw; int tab; RECT rc; };
    inline std::vector<TabItemInfo> g_tabItems;
    inline HWND g_hTabCtrl = NULL;
    inline void applySettingsTab(HWND parent, int tabIdx)
    {
        for (const auto &it : g_tabItems)
        {
            if (!IsWindow(it.hw) || it.tab < 0) continue;
            bool vis = (it.tab == tabIdx);
            ShowWindow(it.hw, vis ? SW_SHOW : SW_HIDE);
            if (vis)
            {
                SetWindowPos(it.hw, NULL, it.rc.left, it.rc.top, it.rc.right - it.rc.left, it.rc.bottom - it.rc.top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }
        InvalidateRect(parent, NULL, TRUE);
    }
    inline BOOL CALLBACK collectTabChildProc(HWND child, LPARAM lp)
    {
        HWND parent = reinterpret_cast<HWND>(lp);
        if (child == g_hTabCtrl) return TRUE;
        RECT rc{};
        GetWindowRect(child, &rc);
        MapWindowPoints(NULL, parent, reinterpret_cast<LPPOINT>(&rc), 2);
        int tab = (rc.top >= 570) ? -1 : 0;
        g_tabItems.push_back({child, tab, rc});
        return TRUE;
    }
    constexpr int ID_BTN_APPLY = 4013;

    inline const char *getActionLabel(int idx)
    {
        static const char *labels[HK_COUNT] = {
            "Кража курсора", "Клубки ниток", "Автономная жизнь", "Лазанье по окнам",
            "Смена скина", "Смена эффекта", "Лазерная указка", "Коллизии котов",
            "Видимость на записи", "Спрятать стаю", "Сидеть на месте", "Подсказки (HUD)",
            "Добавить кота", "Убрать кота", "Увеличить размер", "Уменьшить размер",
            "Реакция на музыку", "Батут на экране", "Звуки котиков", "Выход"};
        return (idx >= 0 && idx < HK_COUNT) ? labels[idx] : "";
    }

    inline std::string formatHotkey(const HotkeyBind &hk)
    {
        if (hk.vk == 0)
            return "Не назначено";
        std::string res;
        if (hk.ctrl)
            res += "Ctrl + ";
        if (hk.alt)
            res += "Alt + ";
        if (hk.shift)
            res += "Shift + ";
        if (hk.requireA)
            res += "A + ";

        if (hk.vk >= '0' && hk.vk <= '9')
            res += (char)hk.vk;
        else if (hk.vk >= 'A' && hk.vk <= 'Z')
            res += (char)hk.vk;
        else if (hk.vk == VK_UP)
            res += "Up";
        else if (hk.vk == VK_DOWN)
            res += "Down";
        else if (hk.vk == VK_LEFT)
            res += "Left";
        else if (hk.vk == VK_RIGHT)
            res += "Right";
        else if (hk.vk == VK_END)
            res += "End";
        else if (hk.vk == VK_HOME)
            res += "Home";
        else if (hk.vk == VK_SPACE)
            res += "Space";
        else if (hk.vk >= VK_F1 && hk.vk <= VK_F12)
            res += "F" + std::to_string(hk.vk - VK_F1 + 1);
        else
        {
            char buf[32];
            UINT scan = MapVirtualKeyA(hk.vk, MAPVK_VK_TO_VSC);
            if (GetKeyNameTextA(scan << 16, buf, sizeof(buf)) > 0)
                res += buf;
            else
                res += "Key(" + std::to_string(hk.vk) + ")";
        }
        return res;
    }

    inline bool isSystemDarkTheme()
    {
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey) != ERROR_SUCCESS)
            return false;
        DWORD val = 1, sz = sizeof(val);
        RegQueryValueExA(hKey, "AppsUseLightTheme", NULL, NULL, (LPBYTE)&val, &sz);
        RegCloseKey(hKey);
        return (val == 0);
    }

    inline void applyWindowTheme(HWND hwnd, bool dark)
    {
        BOOL useDark = dark ? TRUE : FALSE;
        DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
        DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));

        HMODULE hUx = LoadLibraryA("uxtheme.dll");
        if (hUx)
        {
            using fnSetWindowTheme = HRESULT(WINAPI *)(HWND, LPCWSTR, LPCWSTR);
            auto pSetWindowTheme = reinterpret_cast<fnSetWindowTheme>(reinterpret_cast<void(*)()>(GetProcAddress(hUx, "SetWindowTheme")));
            if (pSetWindowTheme)
            {
                struct ThemeParam
                {
                    fnSetWindowTheme fn;
                    LPCWSTR name;
                };
                ThemeParam tp = {pSetWindowTheme, dark ? L"DarkMode_Explorer" : NULL};
                EnumChildWindows(hwnd, [](HWND hChild, LPARAM lParam) -> BOOL
                                 {
                    auto* p = reinterpret_cast<ThemeParam*>(lParam);
                    char cls[64] = {};
                    GetClassNameA(hChild, cls, sizeof(cls));
                    std::string c(cls);
                    if (c == "ComboBox")
                    {
                        p->fn(hChild, p->name, NULL);
                        SendMessageA(hChild, WM_THEMECHANGED, 0, 0);
                    }
                    else if (c == "msctls_trackbar32")
                    {
                        ShowWindow(hChild, SW_HIDE);
                        ShowWindow(hChild, SW_SHOW);
                    }
                    return TRUE; }, reinterpret_cast<LPARAM>(&tp));
            }
            FreeLibrary(hUx);
        }
        RedrawWindow(hwnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    }

    struct DialogContext
    {
        AppSettings *cfg = nullptr;
        bool saved = false;
        bool closed = false;
        bool checkUpdateNow = false;
        bool reloadTheme = false;
        bool isDark = false;
        HBRUSH hDarkBgBrush = nullptr;
        int listeningAction = -1;

        HWND hSliderCats = nullptr, hLblCats = nullptr;
        HWND hSliderScale = nullptr, hLblScale = nullptr;
        HWND hSliderAlpha = nullptr, hLblAlpha = nullptr;
        HWND hComboSkin = nullptr, hComboEffect = nullptr;
        HWND hSliderSnowSize = nullptr, hLblSnowSize = nullptr;

        HWND hChkSteal = nullptr, hChkYarn = nullptr, hChkAuto = nullptr;
        HWND hChkClaws = nullptr, hChkColl = nullptr, hChkLaser = nullptr;

        HWND hChkDayNight = nullptr, hSliderDaySpeed = nullptr, hLblDaySpeed = nullptr, hChkCelestials = nullptr;
        HWND hSliderSleep = nullptr, hLblSleep = nullptr;
        HWND hComboTheme = nullptr;
        HWND hChkMusic = nullptr, hChkTramp = nullptr, hChkSound = nullptr;
        HWND hSliderTrampCount = nullptr, hLblTrampCount = nullptr;
        HWND hSliderTrampScale = nullptr, hLblTrampScale = nullptr;
        HWND hChkStart = nullptr, hChkUpdate = nullptr, hChkCapture = nullptr, hChkHud = nullptr;

        HWND hBtnBind[HK_COUNT] = {};
    };

    inline constexpr int ID_SLIDER_CATS = 3001;
    inline constexpr int ID_SLIDER_SCALE = 3002;
    inline constexpr int ID_SLIDER_ALPHA = 3003;
    inline constexpr int ID_SLIDER_DAYSPEED = 3004;
    inline constexpr int ID_BTN_RESET_KEYS = 3010;
    inline constexpr int ID_BTN_SAVE_CLOSE = 3011;
    inline constexpr int ID_BTN_BIND_BASE = 3100;

    inline void updateSliderLabels(DialogContext *ctx)
    {
        char buf[64];
        int cats = (int)SendMessageA(ctx->hSliderCats, TBM_GETPOS, 0, 0);
        sprintf_s(buf, "Котиков: %d", cats);
        SetWindowTextA(ctx->hLblCats, buf);

        int sc = (int)SendMessageA(ctx->hSliderScale, TBM_GETPOS, 0, 0);
        sprintf_s(buf, "Масштаб: %dx", sc);
        SetWindowTextA(ctx->hLblScale, buf);

        int al = (int)SendMessageA(ctx->hSliderAlpha, TBM_GETPOS, 0, 0);
        sprintf_s(buf, "Прозрачность: %d", al);
        SetWindowTextA(ctx->hLblAlpha, buf);

        int spd = (int)SendMessageA(ctx->hSliderDaySpeed, TBM_GETPOS, 0, 0);
        sprintf_s(buf, "Скорость суток: %.1fx", spd / 10.0f);
        SetWindowTextA(ctx->hLblDaySpeed, buf);
    }

    inline void updateCheckLabels(DialogContext *ctx)
    {
        auto syncChk = [](HWND hChk, const char *baseTitle)
        {
            if (!hChk)
                return;
            bool on = (SendMessageA(hChk, BM_GETCHECK, 0, 0) == BST_CHECKED);
            std::string full = std::string(baseTitle) + (on ? "" : "");
            SetWindowTextA(hChk, full.c_str());
        };

        syncChk(ctx->hChkSteal, "Кража курсора");
        syncChk(ctx->hChkYarn, "Клубки ниток");
        syncChk(ctx->hChkAuto, "Автономная жизнь");
        syncChk(ctx->hChkClaws, "Лазанье по окнам");
        syncChk(ctx->hChkColl, "Коллизии котов");
        syncChk(ctx->hChkLaser, "Лазерная указка");
        syncChk(ctx->hChkDayNight, "День и ночь");
        syncChk(ctx->hChkCelestials, "Солнце и луна");
        syncChk(ctx->hChkMusic, "Реакция на музыку");
        syncChk(ctx->hChkTramp, "Батуты на экране");
        syncChk(ctx->hChkSound, "Звуки котиков");
        syncChk(ctx->hChkStart, "Автозапуск Windows");
        syncChk(ctx->hChkUpdate, "Автообновление");
        syncChk(ctx->hChkCapture, "Видимость на записи");
        syncChk(ctx->hChkHud, "Подсказки (HUD)");
    }

    template <typename Ctx>
    inline void readControlsToConfig(Ctx *ctx)
    {
        ctx->cfg->catCount = (int)SendMessageA(ctx->hSliderCats, TBM_GETPOS, 0, 0);
        ctx->cfg->scale = (int)SendMessageA(ctx->hSliderScale, TBM_GETPOS, 0, 0);
        ctx->cfg->catAlpha = (int)SendMessageA(ctx->hSliderAlpha, TBM_GETPOS, 0, 0);
        ctx->cfg->skinIndex = (int)SendMessageA(ctx->hComboSkin, CB_GETCURSEL, 0, 0);
        ctx->cfg->effectMode = (int)SendMessageA(ctx->hComboEffect, CB_GETCURSEL, 0, 0);
        ctx->cfg->stealCursorMode = (SendMessageA(ctx->hChkSteal, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->yarnMode = (SendMessageA(ctx->hChkYarn, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->autonomousLife = (SendMessageA(ctx->hChkAuto, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->allowSurfaceClimb = (SendMessageA(ctx->hChkClaws, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->enableCatCollisions = (SendMessageA(ctx->hChkColl, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->laserMode = (SendMessageA(ctx->hChkLaser, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->dayNightEnabled = (SendMessageA(ctx->hChkDayNight, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->showCelestials = (SendMessageA(ctx->hChkCelestials, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->dayNightSpeed = (int)SendMessageA(ctx->hSliderDaySpeed, TBM_GETPOS, 0, 0);
        ctx->cfg->sleepDelaySec = (int)SendMessageA(ctx->hSliderSleep, TBM_GETPOS, 0, 0);
        ctx->cfg->musicReaction = (SendMessageA(ctx->hChkMusic, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->trampolineMode = (SendMessageA(ctx->hChkTramp, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->trampolineCount = (int)SendMessageA(ctx->hSliderTrampCount, TBM_GETPOS, 0, 0);
        ctx->cfg->trampolineScale = (int)SendMessageA(ctx->hSliderTrampScale, TBM_GETPOS, 0, 0);
        ctx->cfg->catSounds = (SendMessageA(ctx->hChkSound, BM_GETCHECK, 0, 0) == BST_CHECKED);
        ctx->cfg->snowSize = (int)SendMessageA(ctx->hSliderSnowSize, TBM_GETPOS, 0, 0);
        ctx->cfg->themeMode = (int)SendMessageA(ctx->hComboTheme, CB_GETCURSEL, 0, 0);
    }

    inline LRESULT CALLBACK SettingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        DialogContext *ctx = reinterpret_cast<DialogContext *>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

        if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
        {
            if (ctx && ctx->listeningAction >= 0 && ctx->listeningAction < HK_COUNT)
            {
                int vk = (int)wParam;
                if (vk != VK_CONTROL && vk != VK_MENU && vk != VK_SHIFT && vk != VK_LWIN && vk != VK_RWIN)
                {
                    if (vk == VK_ESCAPE)
                    {
                        SetWindowTextA(ctx->hBtnBind[ctx->listeningAction], formatHotkey(ctx->cfg->keys[ctx->listeningAction]).c_str());
                        ctx->listeningAction = -1;
                        return 0;
                    }
                    HotkeyBind nb;
                    nb.vk = vk;
                    nb.ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
                    nb.alt = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
                    nb.shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
                    nb.requireA = (vk != 'A') && ((GetAsyncKeyState('A') & 0x8000) != 0);

                    ctx->cfg->keys[ctx->listeningAction] = nb;
                    SetWindowTextA(ctx->hBtnBind[ctx->listeningAction], formatHotkey(nb).c_str());
                    ctx->listeningAction = -1;
                    return 0;
                }
            }
        }

        switch (msg)
        {
        case WM_CREATE:
        {
            CREATESTRUCTA *cs = reinterpret_cast<CREATESTRUCTA *>(lParam);
            ctx = reinterpret_cast<DialogContext *>(cs->lpCreateParams);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
            HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

            auto makeLabel = [&](const char *txt, int x, int y, int w, int h) -> HWND
            {
                HWND hw = CreateWindowExA(0, "STATIC", txt, WS_CHILD | WS_VISIBLE, x, y, w, h, hwnd, NULL, cs->hInstance, NULL);
                SendMessageA(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            auto makeCheck = [&](const char *txt, int x, int y, int w, bool val) -> HWND
            {
                HWND hw = CreateWindowExA(0, "BUTTON", txt, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x, y, w, 22, hwnd, NULL, cs->hInstance, NULL);
                SendMessageA(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                SendMessageA(hw, BM_SETCHECK, val ? BST_CHECKED : BST_UNCHECKED, 0);
                return hw;
            };
            auto makeSlider = [&](int id, int x, int y, int w, int minV, int maxV, int curV) -> HWND
            {
                HWND hw = CreateWindowExA(0, TRACKBAR_CLASSA, "", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS | TBS_TRANSPARENTBKGND, x, y, w, 24, hwnd, (HMENU)(INT_PTR)id, cs->hInstance, NULL);
                SendMessageA(hw, TBM_SETRANGE, TRUE, MAKELPARAM(minV, maxV));
                SendMessageA(hw, TBM_SETPOS, TRUE, curV);
                return hw;
            };

            // --- Левая колонка: Основные параметры ---
            ctx->hLblCats = makeLabel("Котиков: 1", 16, 14, 165, 18);
            ctx->hSliderCats = makeSlider(ID_SLIDER_CATS, 190, 12, 180, 0, 50, ctx->cfg->catCount);

            ctx->hLblScale = makeLabel("Масштаб: 4x", 16, 44, 165, 18);
            ctx->hSliderScale = makeSlider(ID_SLIDER_SCALE, 190, 42, 180, 2, 10, ctx->cfg->scale);

            ctx->hLblAlpha = makeLabel("Прозрачность: 255", 16, 74, 165, 18);
            ctx->hSliderAlpha = makeSlider(ID_SLIDER_ALPHA, 190, 72, 180, 25, 255, ctx->cfg->catAlpha);

            makeLabel("Скин котиков:", 16, 108, 165, 20);
            ctx->hComboSkin = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 190, 105, 180, 220, hwnd, NULL, cs->hInstance, NULL);
            SendMessageA(ctx->hComboSkin, WM_SETFONT, (WPARAM)hFont, TRUE);

            makeLabel("Погодный эффект:", 16, 138, 165, 20);
            ctx->hComboEffect = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 190, 135, 180, 185, hwnd, NULL, cs->hInstance, NULL);
            SendMessageA(ctx->hComboEffect, WM_SETFONT, (WPARAM)hFont, TRUE);
            const char *effNames[6] = {"Выключено", "Лёгкий снег", "Вечеринка", "Глубокие сугробы", "Лепестки сакуры", "Светлячки"};
            for (int i = 0; i < 6; ++i)
                SendMessageA(ctx->hComboEffect, CB_ADDSTRING, 0, (LPARAM)effNames[i]);
            SendMessageA(ctx->hComboEffect, CB_SETCURSEL, ctx->cfg->effectMode, 0);

            ctx->hLblSnowSize = makeLabel(("Размер снежинок: " + std::to_string(ctx->cfg->snowSize) + "x").c_str(), 16, 168, 165, 18);
            ctx->hSliderSnowSize = makeSlider(0, 190, 166, 180, 1, 6, ctx->cfg->snowSize);
            // Режимы поведения
            ctx->hChkSteal = makeCheck("Кража курсора", 16, 202, 180, ctx->cfg->stealCursorMode);
            ctx->hChkYarn = makeCheck("Клубки ниток", 205, 202, 170, ctx->cfg->yarnMode);
            ctx->hChkAuto = makeCheck("Автономная жизнь", 16, 228, 180, ctx->cfg->autonomousLife);
            ctx->hChkClaws = makeCheck("Лазанье по окнам", 205, 228, 170, ctx->cfg->allowSurfaceClimb);
            ctx->hChkColl = makeCheck("Коллизии между котами", 16, 254, 185, ctx->cfg->enableCatCollisions);
            ctx->hChkLaser = makeCheck("Лазерная указка", 205, 254, 170, ctx->cfg->laserMode);

            // День и ночь
            ctx->hChkDayNight = makeCheck("Цикл дня и ночи", 16, 290, 180, ctx->cfg->dayNightEnabled);
            ctx->hChkCelestials = makeCheck("Солнце и луна", 205, 290, 170, ctx->cfg->showCelestials);
            ctx->hLblDaySpeed = makeLabel("Скорость суток: 1.0x", 16, 320, 165, 18);
            ctx->hSliderDaySpeed = makeSlider(ID_SLIDER_DAYSPEED, 190, 318, 180, 1, 50, ctx->cfg->dayNightSpeed);

            // Время до сна
            ctx->hLblSleep = makeLabel(("Сон через: " + std::to_string(ctx->cfg->sleepDelaySec) + " сек").c_str(), 16, 350, 165, 18);
            ctx->hSliderSleep = makeSlider(0, 190, 348, 180, 1, 60, ctx->cfg->sleepDelaySec);

            // Выбор темы оформления
            makeLabel("Тема интерфейса:", 16, 382, 165, 20);
            ctx->hComboTheme = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 190, 379, 180, 120, hwnd, (HMENU)4010, cs->hInstance, NULL);
            SendMessageA(ctx->hComboTheme, WM_SETFONT, (WPARAM)hFont, TRUE);
            const char *themeNames[3] = {"Как в системе", "Светлая", "Тёмная"};
            for (int i = 0; i < 3; ++i)
                SendMessageA(ctx->hComboTheme, CB_ADDSTRING, 0, (LPARAM)themeNames[i]);
            SendMessageA(ctx->hComboTheme, CB_SETCURSEL, ctx->cfg->themeMode, 0);

            // Новые интерактивные режимы
            ctx->hChkMusic = makeCheck("Реакция на музыку", 16, 414, 180, ctx->cfg->musicReaction);
            ctx->hChkTramp = makeCheck("Батуты на экране", 205, 414, 170, ctx->cfg->trampolineMode);
            ctx->hChkSound = makeCheck("Звуки котиков", 16, 440, 180, ctx->cfg->catSounds);

            ctx->hLblTrampCount = makeLabel(("Батутов: " + std::to_string(ctx->cfg->trampolineCount)).c_str(), 16, 470, 165, 18);
            ctx->hSliderTrampCount = makeSlider(0, 190, 468, 180, 1, 10, ctx->cfg->trampolineCount);

            ctx->hLblTrampScale = makeLabel(("Размер батутов: " + std::to_string(ctx->cfg->trampolineScale) + "x").c_str(), 16, 498, 165, 18);
            ctx->hSliderTrampScale = makeSlider(0, 190, 496, 180, 2, 10, ctx->cfg->trampolineScale);

            // Системные настройки
            ctx->hChkStart = makeCheck("Автозапуск Windows", 16, 530, 180, ctx->cfg->autoStart);
            ctx->hChkUpdate = makeCheck("Автообновление", 205, 530, 170, ctx->cfg->autoUpdate);
            ctx->hChkCapture = makeCheck("Видимость на записи", 16, 556, 180, ctx->cfg->captureVisible);
            ctx->hChkHud = makeCheck("Подсказки (HUD)", 205, 556, 170, ctx->cfg->showHud);

            HWND hCheckUpd = CreateWindowExA(0, "BUTTON", "Проверить обновления", WS_CHILD | BS_PUSHBUTTON, 16, 590, 155, 32, hwnd, (HMENU)4011, cs->hInstance, NULL);
            SendMessageA(hCheckUpd, WM_SETFONT, (WPARAM)hFont, TRUE);

            ctx->hDarkBgBrush = CreateSolidBrush(RGB(32, 32, 32));
            ctx->isDark = (ctx->cfg->themeMode == 2) || (ctx->cfg->themeMode == 0 && isSystemDarkTheme());
            applyWindowTheme(hwnd, ctx->isDark);

            // --- Правая колонка: Горячие клавиши ---
            makeLabel("Горячие клавиши (нажмите кнопку для смены):", 395, 14, 345, 18);
            for (int i = 0; i < HK_COUNT; ++i)
            {
                int rowY = 38 + i * 24;
                makeLabel(getActionLabel(i), 395, rowY + 3, 175, 18);
                ctx->hBtnBind[i] = CreateWindowExA(
                    0, "BUTTON", formatHotkey(ctx->cfg->keys[i]).c_str(),
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    575, rowY, 165, 22,
                    hwnd, (HMENU)(INT_PTR)(ID_BTN_BIND_BASE + i), cs->hInstance, NULL);
                SendMessageA(ctx->hBtnBind[i], WM_SETFONT, (WPARAM)hFont, TRUE);
            }

            HWND hReset = CreateWindowExA(0, "BUTTON", "Сбросить клавиши", WS_CHILD | BS_PUSHBUTTON, 179, 590, 132, 32, hwnd, (HMENU)(INT_PTR)ID_BTN_RESET_KEYS, cs->hInstance, NULL);
            CreateWindowExA(0, "BUTTON", "Сбросить всё", WS_CHILD | BS_PUSHBUTTON, 319, 590, 110, 32, hwnd, (HMENU)(INT_PTR)ID_BTN_RESET_ALL, cs->hInstance, NULL);
            CreateWindowExA(0, "BUTTON", "Применить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 466, 590, 108, 32, hwnd, (HMENU)(INT_PTR)ID_BTN_APPLY, cs->hInstance, NULL);
            SendMessageA(hReset, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hSave = CreateWindowExA(0, "BUTTON", "Сохранить и закрыть", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 582, 590, 160, 32, hwnd, (HMENU)(INT_PTR)ID_BTN_SAVE_CLOSE, cs->hInstance, NULL);
            HWND hMore = CreateWindowExA(0, "BUTTON", "Действия...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 16, 590, 120, 32, hwnd, (HMENU)(INT_PTR)ID_BTN_MORE, cs->hInstance, NULL);
            SendMessageA(hMore, WM_SETFONT, (WPARAM)hFont, TRUE);
            g_tabItems.clear();
            g_hTabCtrl = CreateWindowExA(0, WC_TABCONTROLA, "", WS_CHILD | TCS_TABS | TCS_OWNERDRAWFIXED, 0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)ID_TAB_MAIN, cs->hInstance, NULL);
            SendMessageA(g_hTabCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);
            TCITEMA ti{}; ti.mask = TCIF_TEXT;
            ti.pszText = const_cast<char *>("Основное");
            SendMessageA(g_hTabCtrl, TCM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&ti));
            ti.pszText = const_cast<char *>("Горячие клавиши");
            SendMessageA(g_hTabCtrl, TCM_INSERTITEMA, 1, reinterpret_cast<LPARAM>(&ti));
            EnumChildWindows(hwnd, collectTabChildProc, reinterpret_cast<LPARAM>(hwnd));
            applySettingsTab(hwnd, 0);
            SetTimer(hwnd, 4098, 120, NULL);

            SendMessageA(hSave, WM_SETFONT, (WPARAM)hFont, TRUE);

            updateSliderLabels(ctx);
            updateCheckLabels(ctx);
            return 0;
        }
        case WM_ERASEBKGND:
        {
            if (ctx && ctx->isDark && ctx->hDarkBgBrush)
            {
                RECT rc;
                GetClientRect(hwnd, &rc);
                FillRect((HDC)wParam, &rc, ctx->hDarkBgBrush);
                return 1;
            }
            break;
        }

        case WM_CTLCOLORDLG:
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        {
            HDC hdc = (HDC)wParam;
            if (ctx && ctx->isDark && ctx->hDarkBgBrush)
            {
                SetTextColor(hdc, RGB(240, 240, 240));
                SetBkColor(hdc, RGB(32, 32, 32));
                return (INT_PTR)ctx->hDarkBgBrush;
            }
            else
            {
                SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor(hdc, GetSysColor(COLOR_BTNFACE));
                return (INT_PTR)GetSysColorBrush(COLOR_BTNFACE);
            }
        }

        case WM_HSCROLL:
        {
            if (ctx)
                updateSliderLabels(ctx);

            if ((HWND)lParam == ctx->hSliderSleep)
            {
                int v = (int)SendMessageA(ctx->hSliderSleep, TBM_GETPOS, 0, 0);
                SetWindowTextA(ctx->hLblSleep, ("Сон через: " + std::to_string(v) + " сек").c_str());
            }
            if ((HWND)lParam == ctx->hSliderSnowSize)
            {
                int v = (int)SendMessageA(ctx->hSliderSnowSize, TBM_GETPOS, 0, 0);
                SetWindowTextA(ctx->hLblSnowSize, ("Размер снежинок: " + std::to_string(v) + "x").c_str());
            }
            if ((HWND)lParam == ctx->hSliderTrampCount)
            {
                int v = (int)SendMessageA(ctx->hSliderTrampCount, TBM_GETPOS, 0, 0);
                SetWindowTextA(ctx->hLblTrampCount, ("Батутов: " + std::to_string(v)).c_str());
            }
            if ((HWND)lParam == ctx->hSliderTrampScale)
            {
                int v = (int)SendMessageA(ctx->hSliderTrampScale, TBM_GETPOS, 0, 0);
                SetWindowTextA(ctx->hLblTrampScale, ("Размер батутов: " + std::to_string(v) + "x").c_str());
            }

            return 0;
        }
        case WM_DRAWITEM:
        {
            DRAWITEMSTRUCT *dis = reinterpret_cast<DRAWITEMSTRUCT *>(lParam);
            if (dis && dis->CtlID == 4099) {
                int sIdx = ctx && ctx->hComboSkin ? std::max(0, (int)SendMessageA(ctx->hComboSkin, CB_GETCURSEL, 0, 0)) : 0;
                int eIdx = ctx && ctx->hComboEffect ? std::max(0, (int)SendMessageA(ctx->hComboEffect, CB_GETCURSEL, 0, 0)) : 0;
                drawSettingsPreview(dis->hDC, sIdx, eIdx, ctx ? ctx->isDark : true);
                return TRUE;
            }
            if (dis && dis->CtlID == ID_TAB_MAIN)
            {
                bool sel = (dis->itemState & ODS_SELECTED) != 0;
                bool dark = ctx ? ctx->isDark : true;
                COLORREF bg = dark ? (sel ? RGB(52, 54, 66) : RGB(30, 31, 38)) : (sel ? RGB(255, 255, 255) : RGB(228, 231, 236));
                COLORREF fg = dark ? (sel ? RGB(245, 246, 250) : RGB(175, 180, 192)) : RGB(28, 32, 38);
                HBRUSH br = CreateSolidBrush(bg);
                FillRect(dis->hDC, &dis->rcItem, br);
                DeleteObject(br);
                if (sel)
                {
                    RECT acc{dis->rcItem.left + 8, dis->rcItem.bottom - 2, dis->rcItem.right - 8, dis->rcItem.bottom};
                    HBRUSH ab = CreateSolidBrush(RGB(115, 165, 255));
                    FillRect(dis->hDC, &acc, ab);
                    DeleteObject(ab);
                }
                SetBkMode(dis->hDC, TRANSPARENT);
                SetTextColor(dis->hDC, fg);
                const char *lbl = (dis->itemID == 0) ? "Основное" : "Горячие клавиши";
                DrawTextA(dis->hDC, lbl, -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                return TRUE;
            }
            break;
        }
        case WM_NOTIFY:
        {
            NMHDR *nm = reinterpret_cast<NMHDR *>(lParam);
            if (nm && nm->idFrom == ID_TAB_MAIN && nm->code == TCN_SELCHANGE)
            {
                int sel = (int)SendMessageA(g_hTabCtrl, TCM_GETCURSEL, 0, 0);
                applySettingsTab(hwnd, sel);
                return 0;
            }
            break;
        }
        case WM_TIMER:
        {
            if (wParam == 4098 && ctx)
            {
                static int prevS = -1, prevE = -1;
                int curS = ctx->hComboSkin ? (int)SendMessageA(ctx->hComboSkin, CB_GETCURSEL, 0, 0) : 0;
                int curE = ctx->hComboEffect ? (int)SendMessageA(ctx->hComboEffect, CB_GETCURSEL, 0, 0) : 0;
                if (curS != prevS || curE != prevE)
                {
                    prevS = curS;
                    prevE = curE;
                    RECT pr{760, 30, 970, 290};
                    InvalidateRect(hwnd, &pr, TRUE);
                    UpdateWindow(hwnd);
                }
                return 0;
            }
            break;
        }
        case WM_PAINT:
        {
            PAINTSTRUCT ps{}; HDC hdc = BeginPaint(hwnd, &ps);
            int sIdx = ctx && ctx->hComboSkin ? std::max(0, (int)SendMessageA(ctx->hComboSkin, CB_GETCURSEL, 0, 0)) : 0;
            int eIdx = ctx && ctx->hComboEffect ? std::max(0, (int)SendMessageA(ctx->hComboEffect, CB_GETCURSEL, 0, 0)) : 0;
                        char sBuf[64] = {};
            if (ctx && ctx->hComboSkin && sIdx >= 0) SendMessageA(ctx->hComboSkin, CB_GETLBTEXT, (WPARAM)sIdx, (LPARAM)sBuf);
            std::string sName(sBuf);
            int mappedSkin = 0;
            if (sName.find("Royal") != std::string::npos) mappedSkin = 99;
            else if (sName.find("Cyber") != std::string::npos) mappedSkin = 2;
            else if (sName.find("Ninja") != std::string::npos) mappedSkin = 3;
            else if (sName.find("Realistic") != std::string::npos) mappedSkin = 4;
            else if (sName.find("Astro") != std::string::npos) mappedSkin = 5;
            else if (sName.find("Wizard") != std::string::npos) mappedSkin = 6;
            else if (sName.find("Pirate") != std::string::npos) mappedSkin = 7;
            else if (sName.find("Winter") != std::string::npos) mappedSkin = 8;
            else if (sName.find("Party") != std::string::npos) mappedSkin = 9;
            RECT _allRc{}; GetClientRect(hwnd, &_allRc);
            bool _dk = ctx ? ctx->isDark : true;
            RECT _topLine{0, 0, _allRc.right, 2};
            HBRUSH _accBr = CreateSolidBrush(_dk ? RGB(92, 142, 238) : RGB(66, 118, 218));
            FillRect(hdc, &_topLine, _accBr);
            DeleteObject(_accBr);
            RECT _cardRc{764, 32, 966, 166};
            HBRUSH _pEdge = CreateSolidBrush(_dk ? RGB(86, 132, 224) : RGB(112, 152, 226));
            FrameRect(hdc, &_cardRc, _pEdge);
            DeleteObject(_pEdge);
            drawSettingsPreview(hdc, mappedSkin, eIdx, ctx ? ctx->isDark : true);
            EndPaint(hwnd, &ps); return 0;
        }
        case WM_COMMAND:
        {
            if (!ctx)
                break;
            int id = LOWORD(wParam);
            if (HIWORD(wParam) == BN_CLICKED)
                updateCheckLabels(ctx);
            if (id >= ID_BTN_BIND_BASE && id < ID_BTN_BIND_BASE + HK_COUNT)
            {
                int idx = id - ID_BTN_BIND_BASE;
                if (ctx->listeningAction >= 0)
                    SetWindowTextA(ctx->hBtnBind[ctx->listeningAction], formatHotkey(ctx->cfg->keys[ctx->listeningAction]).c_str());
                ctx->listeningAction = idx;
                SetWindowTextA(ctx->hBtnBind[idx], "[ Нажмите сочетание... ]");
                SetFocus(hwnd);
                return 0;
            }
            if (id == 4010 && HIWORD(wParam) == CBN_SELCHANGE)
            {
                int sel = (int)SendMessageA(ctx->hComboTheme, CB_GETCURSEL, 0, 0);
                ctx->cfg->themeMode = sel;
                ctx->isDark = (sel == 2) || (sel == 0 && isSystemDarkTheme());
                applyWindowTheme(hwnd, ctx->isDark);

                HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrA(hwnd, GWLP_HINSTANCE);
                auto recreateSlider = [&](HWND &hSl, int slId, int x, int y, int w, int minV, int maxV)
                {
                    int cur = (int)SendMessageA(hSl, TBM_GETPOS, 0, 0);
                    DestroyWindow(hSl);
                    hSl = CreateWindowExA(0, TRACKBAR_CLASSA, "", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS | TBS_TRANSPARENTBKGND, x, y, w, 24, hwnd, (HMENU)(INT_PTR)slId, hInst, NULL);
                    SendMessageA(hSl, TBM_SETRANGE, TRUE, MAKELPARAM(minV, maxV));
                    SendMessageA(hSl, TBM_SETPOS, TRUE, cur);
                };

                recreateSlider(ctx->hSliderCats, ID_SLIDER_CATS, 190, 12, 180, 0, 50);
                recreateSlider(ctx->hSliderScale, ID_SLIDER_SCALE, 190, 42, 180, 2, 10);
                recreateSlider(ctx->hSliderAlpha, ID_SLIDER_ALPHA, 190, 72, 180, 25, 255);
                recreateSlider(ctx->hSliderSnowSize, 0, 190, 166, 180, 1, 6);
                recreateSlider(ctx->hSliderDaySpeed, ID_SLIDER_DAYSPEED, 190, 318, 180, 1, 50);
                recreateSlider(ctx->hSliderSleep, 0, 190, 348, 180, 1, 60);
                recreateSlider(ctx->hSliderSnowSize, 0, 190, 166, 180, 1, 6);
                recreateSlider(ctx->hSliderTrampCount, 0, 190, 468, 180, 1, 10);
                recreateSlider(ctx->hSliderTrampScale, 0, 190, 496, 180, 2, 10);

                return 0;
            }

            if (id == 4011)
            {
                ctx->checkUpdateNow = true;
                ctx->closed = true;
                DestroyWindow(hwnd);
                return 0;
            }
            if (id == ID_BTN_RESET_KEYS)
            {
                ctx->cfg->resetDefaultHotkeys();
                ctx->listeningAction = -1;
                for (int i = 0; i < HK_COUNT; ++i)
                    SetWindowTextA(ctx->hBtnBind[i], formatHotkey(ctx->cfg->keys[i]).c_str());
                return 0;
            }
            if (id == ID_BTN_MORE)
            {
                HMENU hm = CreatePopupMenu();
                AppendMenuA(hm, MF_STRING, 4011, "Проверить обновления");
                AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
                AppendMenuA(hm, MF_STRING, ID_BTN_RESET_KEYS, "Сбросить клавиши");
                AppendMenuA(hm, MF_STRING, ID_BTN_RESET_ALL, "Сбросить всё");
                POINT pt{16, 590};
                ClientToScreen(hwnd, &pt);
                TrackPopupMenu(hm, TPM_LEFTALIGN | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(hm);
                return 0;
            }
            if (id == ID_BTN_RESET_ALL)
            {
                if (MessageBoxA(hwnd, "Вернуть все настройки к значениям по умолчанию?", AppMeta::SettingsTitle, MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    *ctx->cfg = AppSettings{};
                    ctx->listeningAction = -1;
                    SendMessageA(ctx->hSliderCats, TBM_SETPOS, TRUE, ctx->cfg->catCount);
                    SendMessageA(ctx->hSliderScale, TBM_SETPOS, TRUE, ctx->cfg->scale);
                    SendMessageA(ctx->hSliderAlpha, TBM_SETPOS, TRUE, ctx->cfg->catAlpha);
                    SendMessageA(ctx->hComboSkin, CB_SETCURSEL, ctx->cfg->skinIndex, 0);
                    SendMessageA(ctx->hComboEffect, CB_SETCURSEL, ctx->cfg->effectMode, 0);
                    SendMessageA(ctx->hComboTheme, CB_SETCURSEL, ctx->cfg->themeMode, 0);
                    for (int i = 0; i < HK_COUNT; ++i)
                        SetWindowTextA(ctx->hBtnBind[i], formatHotkey(ctx->cfg->keys[i]).c_str());
                    ctx->saved = true;
                }
                return 0;
            }
            if (id == ID_BTN_APPLY)
            {
                readControlsToConfig(ctx);
                ctx->saved = true;
                return 0;
            }
            if (id == ID_BTN_SAVE_CLOSE)
            {
                readControlsToConfig(ctx);
                ctx->saved = true;
                ctx->closed = true;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
        {
            if (ctx)
            {
                if (ctx->hDarkBgBrush)
                {
                    DeleteObject(ctx->hDarkBgBrush);
                    ctx->hDarkBgBrush = nullptr;
                }
                ctx->closed = true;
            }
            DestroyWindow(hwnd);
            return 0;
        }
        }
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

    inline bool showSettingsWindow(AppSettings &cfg, const std::vector<std::string> &skinNames, bool *outCheckUpdate = nullptr)
    {
        INITCOMMONCONTROLSEX icex = {sizeof(INITCOMMONCONTROLSEX), ICC_BAR_CLASSES};
        InitCommonControlsEx(&icex);

        HINSTANCE hInst = GetModuleHandleA(NULL);
        const char *clsName = AppMeta::SettingsClass;

        WNDCLASSA wc = {};
        wc.lpfnWndProc = SettingsWndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorA(NULL, MAKEINTRESOURCEA(32512));
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = clsName;
        RegisterClassA(&wc);

        int winW = 992;
        int winH = 676;
        int posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
        int posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

        DialogContext ctx;
        ctx.cfg = &cfg;

        HWND hwnd = CreateWindowExA(
            WS_EX_TOPMOST, clsName, AppMeta::SettingsTitle,
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
            posX, posY, winW, winH,
            NULL, NULL, hInst, &ctx);

        if (!hwnd)
            return false;

        for (const auto &s : skinNames)
            SendMessageA(ctx.hComboSkin, CB_ADDSTRING, 0, (LPARAM)s.c_str());
        SendMessageA(ctx.hComboSkin, CB_SETCURSEL, cfg.skinIndex, 0);

        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);

        MSG msg;
        while (!ctx.closed && GetMessageA(&msg, NULL, 0, 0) > 0)
        {
            if (ctx.listeningAction != -1 && (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN))
            {
                int vk = (int)msg.wParam;
                if (vk != VK_CONTROL && vk != VK_MENU && vk != VK_SHIFT && vk != VK_LWIN && vk != VK_RWIN)
                {
                    if (vk == VK_ESCAPE)
                    {
                        SetWindowTextA(ctx.hBtnBind[ctx.listeningAction], formatHotkey(cfg.keys[ctx.listeningAction]).c_str());
                        ctx.listeningAction = -1;
                        continue;
                    }

                    bool ctrlDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
                    bool altDown = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;

                    if (vk == 'A' && ctrlDown && altDown)
                    {
                        SetWindowTextA(ctx.hBtnBind[ctx.listeningAction], "Ctrl + Alt + A + ...");
                        continue;
                    }

                    HotkeyBind nb;
                    nb.vk = vk;
                    nb.ctrl = ctrlDown;
                    nb.alt = altDown;
                    nb.shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
                    nb.requireA = ((GetAsyncKeyState('A') & 0x8000) != 0 && vk != 'A');

                    cfg.keys[ctx.listeningAction] = nb;
                    SetWindowTextA(ctx.hBtnBind[ctx.listeningAction], formatHotkey(nb).c_str());
                    ctx.listeningAction = -1;
                    continue;
                }
            }

            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        if (ctx.hDarkBgBrush)
            DeleteObject(ctx.hDarkBgBrush);

        UnregisterClassA(clsName, hInst);
        if (outCheckUpdate)
            *outCheckUpdate = ctx.checkUpdateNow;
        return ctx.saved;
    }
}
