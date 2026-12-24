#pragma once
#include <windows.h>
#include <dwmapi.h>
#include <algorithm>
#include <vector>
#include "Types.h"

bool isWindowPhysicallyAt(HWND targetHwnd, int px, int py)
{
    if (!targetHwnd || !IsWindow(targetHwnd) || !IsWindowVisible(targetHwnd) || IsIconic(targetHwnd))
        return false;
    RECT rc;
    if (GetWindowRect(targetHwnd, &rc))
    {
        // Смещаем точку проверки чуть глубже внутрь заголовка окна (+12px), чтобы не попадать в прозрачную рамку DWM
        int safeY = std::max((int)rc.top + 4, std::min((int)rc.bottom - 4, py + 7));
        POINT pt = {px, safeY};
        HWND hitHwnd = WindowFromPoint(pt);
        if (!hitHwnd)
            return false;
        return GetAncestor(hitHwnd, GA_ROOT) == targetHwnd;
    }
    POINT pt = {px, py};
    HWND hitHwnd = WindowFromPoint(pt);
    return hitHwnd && (GetAncestor(hitHwnd, GA_ROOT) == targetHwnd);
}

BoxList getWindowBoxes()
{
    BoxList boxes;

    // 1. Рабочие области всех мониторов (если открыто окно в F11 — пол опускается в самый низ экрана)
    EnumDisplayMonitors(NULL, NULL, [](HMONITOR hMon, HDC, LPRECT, LPARAM lParam) -> BOOL
                        {
        MONITORINFO mi{};
        mi.cbSize = sizeof(MONITORINFO);
        if (GetMonitorInfoA(hMon, &mi))
        {
            HWND fg = GetForegroundWindow();
            bool isFullscreen = false;
            if (fg && IsWindowVisible(fg) && !IsIconic(fg))
            {
                char cls[128] = {};
                GetClassNameA(fg, cls, sizeof(cls));
                std::string cName(cls);
                if (cName != "Progman" && cName != "WorkerW" && cName != "Shell_TrayWnd" && cName != "GhostOverlayMasterClass")
                {
                    RECT fgRect;
                    if (GetWindowRect(fg, &fgRect))
                    {
                        isFullscreen = (fgRect.left <= mi.rcMonitor.left + 2 && fgRect.right >= mi.rcMonitor.right - 2 &&
                                        fgRect.top <= mi.rcMonitor.top + 2 && fgRect.bottom >= mi.rcMonitor.bottom - 2);
                    }
                }
            }
            int floorY = isFullscreen ? mi.rcMonitor.bottom : mi.rcWork.bottom;
            reinterpret_cast<BoxList*>(lParam)->push_back({nullptr, mi.rcMonitor.left - 2000, mi.rcMonitor.right + 2000, floorY, floorY + 800, true});
        }
        return TRUE; }, reinterpret_cast<LPARAM>(&boxes));

    // Страховочный пол по нижней границе виртуального рабочего стола, чтобы коты никогда не проваливались
    int vLeft = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int vBottom = GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN);
    int vRight = vLeft + GetSystemMetrics(SM_CXVIRTUALSCREEN);
    boxes.push_back({nullptr, vLeft - 2000, vRight + 2000, vBottom - 2, vBottom + 1000, true});

    // 2. Видимые неполноэкранные окна
    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL
                {
        if (!IsWindowVisible(hwnd) || IsIconic(hwnd) || IsZoomed(hwnd) || GetWindowTextLengthA(hwnd) == 0)
            return TRUE;

        WINDOWPLACEMENT wp{};
        wp.length = sizeof(WINDOWPLACEMENT);
        if (GetWindowPlacement(hwnd, &wp) && (wp.showCmd == SW_SHOWMINIMIZED || wp.showCmd == SW_SHOWMAXIMIZED))
            return TRUE;

        LONG exStyle = GetWindowLongA(hwnd, GWL_EXSTYLE);
        if ((exStyle & WS_EX_TOOLWINDOW) || (exStyle & WS_EX_NOACTIVATE) || (exStyle & WS_EX_TRANSPARENT))
            return TRUE;

        char className[256];
        GetClassNameA(hwnd, className, sizeof(className));
        std::string cls(className);
        if (cls == "GhostOverlayMasterClass" || cls == "Progman" || cls == "WorkerW" ||
            cls == "Shell_TrayWnd" || cls == "Windows.UI.Core.CoreWindow")
            return TRUE;

        int cloaked = 0;
        DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
        if (cloaked != 0)
            return TRUE;

        RECT rect;
        if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof(rect))))
            GetWindowRect(hwnd, &rect);

        if (rect.left < -30000 || rect.top < -30000)
            return TRUE;

        // Игнорируем окна, растянутые на весь экран (F11, игры без рамки, развёрнутые окна)
        HMONITOR hMon = MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{};
        mi.cbSize = sizeof(MONITORINFO);
        if (GetMonitorInfoA(hMon, &mi))
        {
            bool coversFullMonitor = (rect.left <= mi.rcMonitor.left + 4 && rect.right >= mi.rcMonitor.right - 4 &&
                                      rect.top <= mi.rcMonitor.top + 4 && rect.bottom >= mi.rcMonitor.bottom - 4);
            bool coversWorkArea = (rect.left <= mi.rcWork.left + 4 && rect.right >= mi.rcWork.right - 4 &&
                                   rect.top <= mi.rcWork.top + 4 && rect.bottom >= mi.rcWork.bottom - 4);
            if (coversFullMonitor || coversWorkArea)
                return TRUE;
        }

        if (rect.right - rect.left > 80 && rect.bottom - rect.top > 35)
        {
            reinterpret_cast<BoxList*>(lParam)->push_back({hwnd, rect.left, rect.right, rect.top, rect.bottom, false});
        }
        return TRUE; }, reinterpret_cast<LPARAM>(&boxes));

    return boxes;
}
