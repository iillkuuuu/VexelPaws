#pragma once
#include <windows.h>
#include "../core/GhostOverlay.h"
#include "../ui/SettingsWindow.h"

bool isHotkeyDown(const GhostOverlay &screen, const HotkeyBind &hk)
{
    if (hk.vk == 0)
        return false;
    if (hk.ctrl != screen.isKeyDown(VK_CONTROL))
        return false;
    if (hk.alt != screen.isKeyDown(VK_MENU))
        return false;
    if (hk.shift != screen.isKeyDown(VK_SHIFT))
        return false;
    if (hk.requireA && !screen.isKeyDown('A'))
        return false;

    if (hk.vk >= '0' && hk.vk <= '9')
        return screen.isKeyDown(hk.vk) || screen.isKeyDown(VK_NUMPAD0 + (hk.vk - '0'));

    return screen.isKeyDown(hk.vk);
}
