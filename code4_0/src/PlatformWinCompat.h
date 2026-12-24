#pragma once
#ifndef _WIN32
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using BOOL = int;
using BYTE = unsigned char;
using WORD = unsigned short;
using DWORD = unsigned int;
using UINT = unsigned int;
using LONG = long;
using ULONG_PTR = unsigned long;
using WPARAM = unsigned long;
using LPARAM = long;
using LRESULT = long;
using HWND = void*;
using HINSTANCE = void*;
using HMENU = void*;
using HFONT = void*;
using HBRUSH = void*;
using HANDLE = void*;
struct POINT { long x = 0; long y = 0; };
struct RECT { long left = 0; long top = 0; long right = 0; long bottom = 0; };
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CYVIRTUALSCREEN 79
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_SPACE 0x20
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12

namespace LinuxCompat {
inline Display *display() { static Display *d = XOpenDisplay(nullptr); return d; }
inline int screenW() { Display *d = display(); return d ? DisplayWidth(d, DefaultScreen(d)) : 1920; }
inline int screenH() { Display *d = display(); return d ? DisplayHeight(d, DefaultScreen(d)) : 1080; }
}

inline unsigned long long GetTickCount64() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
inline int GetSystemMetrics(int idx) {
    if (idx == SM_CXSCREEN) return LinuxCompat::screenW();
    if (idx == SM_CYSCREEN || idx == SM_CYVIRTUALSCREEN) return LinuxCompat::screenH();
    return 0;
}
inline BOOL GetCursorPos(POINT *pt) {
    if (!pt) return FALSE;
    Display *d = LinuxCompat::display();
    if (!d) return FALSE;
    Window rootRet = 0, childRet = 0;
    int rx = 0, ry = 0, wx = 0, wy = 0;
    unsigned int mask = 0;
    if (XQueryPointer(d, DefaultRootWindow(d), &rootRet, &childRet, &rx, &ry, &wx, &wy, &mask)) { pt->x = rx; pt->y = ry; return TRUE; }
    return FALSE;
}
inline BOOL SetCursorPos(int x, int y) {
    Display *d = LinuxCompat::display();
    if (!d) return FALSE;
    XWarpPointer(d, None, DefaultRootWindow(d), 0, 0, 0, 0, x, y);
    XFlush(d);
    return TRUE;
}
inline short GetAsyncKeyState(int vk) {
    Display *d = LinuxCompat::display();
    if (!d) return 0;
    if (vk == VK_LBUTTON || vk == VK_RBUTTON) {
        Window rr = 0, cr = 0; int rx = 0, ry = 0, wx = 0, wy = 0; unsigned int mask = 0;
        if (!XQueryPointer(d, DefaultRootWindow(d), &rr, &cr, &rx, &ry, &wx, &wy, &mask)) return 0;
        bool down = (vk == VK_LBUTTON) ? ((mask & Button1Mask) != 0) : ((mask & Button3Mask) != 0);
        return down ? static_cast<short>(0x8000) : 0;
    }
    KeySym ks = NoSymbol;
    if (vk == VK_LEFT) ks = XK_Left;
    else if (vk == VK_RIGHT) ks = XK_Right;
    else if (vk == VK_UP) ks = XK_Up;
    else if (vk == VK_DOWN) ks = XK_Down;
    else if (vk == VK_SPACE) ks = XK_space;
    else if (vk == VK_SHIFT) ks = XK_Shift_L;
    else if (vk == VK_CONTROL) ks = XK_Control_L;
    else if (vk == VK_MENU) ks = XK_Alt_L;
    else if (vk >= 65 && vk <= 90) ks = static_cast<KeySym>(XK_a + (vk - 65));
    if (ks == NoSymbol) return 0;
    char keys[32]{};
    XQueryKeymap(d, keys);
    KeyCode kc = XKeysymToKeycode(d, ks);
    return (kc != 0 && (keys[kc / 8] & (1 << (kc % 8)))) ? static_cast<short>(0x8000) : 0;
}
#endif
