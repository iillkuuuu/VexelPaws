#pragma once
#include <windows.h>
#include <shellapi.h>
#include "../ui/SettingsWindow.h"

#ifndef WM_TRAYICON
#define WM_TRAYICON (WM_USER + 1)
#endif
#ifndef ID_TRAY_SETTINGS
#define ID_TRAY_SETTINGS 1001
#define ID_TRAY_ADD_CAT 1002
#define ID_TRAY_REM_CAT 1003
#define ID_TRAY_HIDE 1004
#define ID_TRAY_UPDATE 1005
#define ID_TRAY_EXIT 1006
#define ID_TRAY_PET_ALL 1007
#define ID_TRAY_CONTROL_CAT 1008
#endif

inline int g_trayCommand = 0;

void applyAppMenuTheme(int themeMode, HWND targetHwnd = nullptr)
{
    HMODULE hUxTheme = LoadLibraryA("uxtheme.dll");
    if (!hUxTheme)
        return;

    using fnAllowDarkModeForWindow = bool(WINAPI *)(HWND, bool);
    using fnSetPreferredAppMode = int(WINAPI *)(int);
    using fnFlushMenuThemes = void(WINAPI *)();

    auto AllowDarkModeForWindow = (fnAllowDarkModeForWindow)GetProcAddress(hUxTheme, MAKEINTRESOURCEA(133));
    auto SetPreferredAppMode = (fnSetPreferredAppMode)GetProcAddress(hUxTheme, MAKEINTRESOURCEA(135));
    auto FlushMenuThemes = (fnFlushMenuThemes)GetProcAddress(hUxTheme, MAKEINTRESOURCEA(136));

    bool allow = (themeMode != 1);
    if (SetPreferredAppMode)
        SetPreferredAppMode(themeMode == 1 ? 3 : (themeMode == 2 ? 2 : 1));
    if (AllowDarkModeForWindow && targetHwnd)
        AllowDarkModeForWindow(targetHwnd, allow);
    if (FlushMenuThemes)
        FlushMenuThemes();

    FreeLibrary(hUxTheme);
}

inline bool g_trayDarkTheme = true;

LRESULT CALLBACK TrayWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static const char *menuTexts[6] = {
        "Настройки...",
        "Добавить кота (+)",
        "Убрать кота (-)",
        "Спрятать / Показать стаю",
        "Проверить обновления...",
        "Выход"};
    static const UINT menuIds[6] = {
        ID_TRAY_SETTINGS, ID_TRAY_ADD_CAT, ID_TRAY_REM_CAT,
        ID_TRAY_HIDE, ID_TRAY_UPDATE, ID_TRAY_EXIT};

    if (msg == WM_MEASUREITEM)
    {
        LPMEASUREITEMSTRUCT mis = (LPMEASUREITEMSTRUCT)lParam;
        if (mis && mis->CtlType == ODT_MENU)
        {
            mis->itemWidth = 210;
            mis->itemHeight = (mis->itemData == 999) ? 9 : 30;
            return TRUE;
        }
    }
    else if (msg == WM_DRAWITEM)
    {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
        if (dis && dis->CtlType == ODT_MENU)
        {
            bool selected = (dis->itemState & ODS_SELECTED) != 0;
            COLORREF bgCol = g_trayDarkTheme
                                 ? (selected ? RGB(55, 58, 66) : RGB(32, 34, 37))
                                 : (selected ? RGB(225, 232, 240) : RGB(248, 249, 250));
            COLORREF txtCol = g_trayDarkTheme ? RGB(235, 237, 240) : RGB(25, 25, 25);

            HBRUSH hBr = CreateSolidBrush(bgCol);
            FillRect(dis->hDC, &dis->rcItem, hBr);
            DeleteObject(hBr);

            if (dis->itemData == 999)
            {
                HPEN hPen = CreatePen(PS_SOLID, 1, g_trayDarkTheme ? RGB(55, 58, 64) : RGB(215, 218, 222));
                HPEN oldPen = (HPEN)SelectObject(dis->hDC, hPen);
                int midY = (dis->rcItem.top + dis->rcItem.bottom) / 2;
                MoveToEx(dis->hDC, dis->rcItem.left + 10, midY, NULL);
                LineTo(dis->hDC, dis->rcItem.right - 10, midY);
                SelectObject(dis->hDC, oldPen);
                DeleteObject(hPen);
            }
            else if (dis->itemData < 6)
            {
                SetBkMode(dis->hDC, TRANSPARENT);
                SetTextColor(dis->hDC, txtCol);
                HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
                HFONT oldFont = (HFONT)SelectObject(dis->hDC, hFont);
                RECT txtRc = dis->rcItem;
                txtRc.left += 14;
                DrawTextA(dis->hDC, menuTexts[dis->itemData], -1, &txtRc, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
                SelectObject(dis->hDC, oldFont);
            }
            return TRUE;
        }
    }
    else if (msg == WM_TRAYICON)
    {
        if (lParam == WM_LBUTTONUP)
        {
            g_trayCommand = ID_TRAY_SETTINGS;
            return 0;
        }
        else if (lParam == WM_RBUTTONUP)
        {
            POINT pt;
            GetCursorPos(&pt);
            HMENU hMenu = CreatePopupMenu();
            AppendMenuA(hMenu, MF_OWNERDRAW, menuIds[0], (LPCSTR)(ULONG_PTR)0);
            AppendMenuA(hMenu, MF_OWNERDRAW | MF_DISABLED, 0, (LPCSTR)(ULONG_PTR)999);
            AppendMenuA(hMenu, MF_OWNERDRAW, menuIds[1], (LPCSTR)(ULONG_PTR)1);
            AppendMenuA(hMenu, MF_OWNERDRAW, menuIds[2], (LPCSTR)(ULONG_PTR)2);
            AppendMenuA(hMenu, MF_OWNERDRAW, menuIds[3], (LPCSTR)(ULONG_PTR)3);
            AppendMenuA(hMenu, MF_OWNERDRAW | MF_DISABLED, 0, (LPCSTR)(ULONG_PTR)999);
            AppendMenuA(hMenu, MF_OWNERDRAW, menuIds[4], (LPCSTR)(ULONG_PTR)4);
            AppendMenuA(hMenu, MF_OWNERDRAW, menuIds[5], (LPCSTR)(ULONG_PTR)5);

            SetForegroundWindow(hwnd);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, NULL);
            DestroyMenu(hMenu);
            if (cmd != 0)
                g_trayCommand = cmd;
            return 0;
        }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}
