#pragma once
#ifndef _WIN32
#include "PlatformWinCompat.h"
#include "AppMeta.h"
#include "LinuxFxLayer.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
struct LinuxGuiState {
    int catCount = 1, scale = 3, catAlpha = 255, skinIndex = 0, effectMode = 0;
    int allowSurfaceClimb = 1, enableCatCollisions = 1, dayNightEnabled = 0, trampolineMode = 0;
    bool yarnMode = false, followMouse = false, laserMode = false, stealCursorMode = false;
};
inline void drawLinuxSettingsWindow(Display *d, Window mw, GC gc, const LinuxGuiState &st, double nowSec) {
    const unsigned long A = 0xFF000000UL;
    auto box = [&](int x, int y, int w, int h, int r, int g, int b) {
        XSetForeground(d, gc, xRgb(r, g, b) | A);
        XFillRectangle(d, mw, gc, x, y, static_cast<unsigned int>(std::max(1, w)), static_cast<unsigned int>(std::max(1, h)));
    };
    auto txt = [&](int x, int y, const std::string &s, int r, int g, int b) {
        XSetForeground(d, gc, xRgb(r, g, b) | A);
        XDrawString(d, mw, gc, x, y, s.c_str(), static_cast<int>(s.size()));
    };
    box(0, 0, 480, 468, 24, 26, 34);
    box(0, 0, 480, 34, 34, 38, 52);
    XSetForeground(d, gc, xRgb(92, 142, 238) | A);
    XDrawRectangle(d, mw, gc, 0, 0, 479, 467);
    txt(14, 22, std::string(AppMeta::FullTitle) + " - Settings (M to close)", 238, 242, 250);
    box(442, 6, 28, 22, 196, 56, 68);
    txt(453, 21, "X", 255, 255, 255);
    static const char *skins[10] = {"Classic","Royal","Cyber","Ninja","Realistic","Astro","Wizard","Pirate","Winter","Party"};
    static const char *effs[6] = {"Off","Light snow","Party","Deep drifts","Sakura","Fireflies"};
    std::vector<std::string> labels = {
        "Cats: " + std::to_string(st.catCount),
        "Scale: " + std::to_string(st.scale),
        "Alpha: " + std::to_string(st.catAlpha),
        std::string("Skin: ") + skins[std::clamp(st.skinIndex, 0, 9)],
        std::string("Effect: ") + effs[std::clamp(st.effectMode, 0, 5)],
        std::string("Yarn balls (Y): ") + (st.yarnMode ? "ON" : "OFF"),
        std::string("Trampolines (T): ") + (st.trampolineMode ? "ON" : "OFF"),
        std::string("Climb windows: ") + (st.allowSurfaceClimb ? "ON" : "OFF"),
        std::string("Collisions: ") + (st.enableCatCollisions ? "ON" : "OFF"),
        std::string("Day/Night: ") + (st.dayNightEnabled ? "ON" : "OFF"),
        std::string("Follow mouse: ") + (st.followMouse ? "ON" : "OFF"),
        std::string("Laser pointer: ") + (st.laserMode ? "ON" : "OFF"),
        std::string("Steal cursor: ") + (st.stealCursorMode ? "ON" : "OFF"),
    };
    for (int i = 0; i < 13; ++i) {
        int ry = 46 + i * 28;
        box(14, ry, 256, 24, 34, 37, 48);
        txt(22, ry + 16, labels[static_cast<size_t>(i)], 232, 236, 244);
        box(208, ry + 2, 26, 20, 56, 64, 84);
        txt(218, ry + 16, "-", 255, 255, 255);
        box(238, ry + 2, 26, 20, 74, 122, 214);
        txt(248, ry + 16, "+", 255, 255, 255);
    }
    box(14, 420, 124, 30, 62, 148, 96);
    txt(36, 439, "Pet all (P)", 255, 255, 255);
    box(146, 420, 124, 30, 186, 54, 66);
    txt(172, 439, "Quit app", 255, 255, 255);
    box(286, 46, 180, 150, 18, 20, 28);
    XSetForeground(d, gc, xRgb(86, 132, 224) | A);
    XDrawRectangle(d, mw, gc, 286, 46, 179, 149);
    int step = static_cast<int>(nowSec * 18.0);
    if (st.effectMode == 1 || st.effectMode == 3) {
        for (int i = 0; i < 12; ++i) box(294 + ((i * 37 + step / 2) % 160), 54 + ((i * 23 + step) % 126), 4, 4, 246, 250, 255);
        if (st.effectMode == 3) box(288, 184, 176, 10, 242, 246, 255);
    } else if (st.effectMode == 2) {
        for (int i = 0; i < 14; ++i) box(294 + ((i * 29 + step / 2) % 160), 54 + ((i * 19 + step) % 126), 5, 5, (i % 2 ? 255 : 82), (i % 3 ? 212 : 92), (i % 2 ? 132 : 255));
    } else if (st.effectMode == 4) {
        for (int i = 0; i < 12; ++i) box(294 + ((i * 31 + step) % 160), 54 + ((i * 21 + step / 2) % 126), 5, 4, 255, 190, 210);
    } else if (st.effectMode == 5) {
        for (int i = 0; i < 10; ++i) if (std::sin(nowSec * 3.0 + i) > -0.2) box(296 + ((i * 41) % 156), 56 + ((i * 27) % 122), 4, 4, 250, 240, 110);
    }
    int ox = 344, oy = 114, u = 2;
    if (st.skinIndex != 8 && st.skinIndex != 6) { box(ox + 4 * u, oy + 6 * u, 5 * u, 4 * u, 238, 148, 66); box(ox + 19 * u, oy + 6 * u, 5 * u, 4 * u, 238, 148, 66); }
    box(ox + 4 * u, oy + 10 * u, 20 * u, 16 * u, 238, 148, 66);
    box(ox + 7 * u, oy + 16 * u, 4 * u, 4 * u, 18, 22, 28);
    box(ox + 17 * u, oy + 16 * u, 4 * u, 4 * u, 18, 22, 28);
    box(ox + 5 * u, oy + 26 * u, 4 * u, 6 * u, 238, 148, 66);
    box(ox + 12 * u, oy + 26 * u, 4 * u, 6 * u, 238, 148, 66);
    box(ox + 19 * u, oy + 26 * u, 4 * u, 6 * u, 238, 148, 66);
    if (st.skinIndex == 1) box(ox + 7 * u, oy + 4 * u, 14 * u, 3 * u, 248, 204, 56);
    else if (st.skinIndex == 2) box(ox + 6 * u, oy + 16 * u, 16 * u, 4 * u, 34, 226, 248);
    else if (st.skinIndex == 3) { box(ox + 1 * u, oy + 13 * u, 26 * u, 2 * u, 204, 28, 34); box(ox + 11 * u, oy + 12 * u, 6 * u, 3 * u, 204, 212, 224); }
    else if (st.skinIndex == 4) { box(ox + 4 * u, oy + 21 * u, 20 * u, 2 * u, 168, 48, 52); box(ox + 13 * u, oy + 22 * u, 2 * u, 2 * u, 248, 204, 56); }
    else if (st.skinIndex == 5) { box(ox + 3 * u, oy + 9 * u, 22 * u, u, 232, 238, 248); box(ox + 3 * u, oy + 10 * u, u, 11 * u, 232, 238, 248); box(ox + 24 * u, oy + 10 * u, u, 11 * u, 232, 238, 248); }
    else if (st.skinIndex == 6) { box(ox + 1 * u, oy + 9 * u, 26 * u, 2 * u, 86, 56, 182); box(ox + 6 * u, oy + 5 * u, 16 * u, 4 * u, 98, 66, 204); }
    else if (st.skinIndex == 7) { box(ox + 4 * u, oy + 8 * u, 20 * u, 3 * u, 184, 32, 42); box(ox + 7 * u, oy + 16 * u, 5 * u, 4 * u, 18, 22, 28); }
    else if (st.skinIndex == 8) { box(ox + 4 * u, oy + 6 * u, 20 * u, 3 * u, 204, 28, 34); box(ox + 4 * u, oy + 9 * u, 20 * u, 2 * u, 248, 248, 252); box(ox + 3 * u, oy + 21 * u, 22 * u, 3 * u, 204, 28, 34); }
    else if (st.skinIndex == 9) { box(ox + 9 * u, oy + 4 * u, 10 * u, 2 * u, 246, 86, 158); box(ox + 11 * u, oy + 2 * u, 6 * u, 2 * u, 72, 218, 252); }
    txt(288, 222, "Cat interaction:", 130, 182, 255);
    txt(288, 242, "Ctrl+Alt+A + LMB: drag", 214, 220, 232);
    txt(288, 260, "Ctrl+Alt+A + RMB: control", 214, 220, 232);
    txt(288, 278, "A/D or Arrows: walk", 214, 220, 232);
    txt(288, 296, "W / Up / Space: jump", 214, 220, 232);
    txt(288, 314, "S: skin   E: effect", 214, 220, 232);
    txt(288, 332, "Ctrl+Q: quit app", 214, 220, 232);
}
#endif
