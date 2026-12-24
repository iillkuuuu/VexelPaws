#pragma once
#ifndef _WIN32
#include "PlatformWinCompat.h"
#include "AppMeta.h"
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>
struct YarnBallItem { float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f; };
struct TrampolineItem { float x = 0.0f, y = 0.0f; int squash = 0; };
struct WeatherParticle { float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f, phase = 0.0f; int size = 4, r = 255, g = 255, b = 255; };
inline unsigned long xRgb(int r, int g, int b) { return (static_cast<unsigned long>(std::clamp(r, 0, 255)) << 16) | (static_cast<unsigned long>(std::clamp(g, 0, 255)) << 8) | static_cast<unsigned long>(std::clamp(b, 0, 255)); }
inline void setClickThroughX11(Display *d, Window w) { Pixmap e = XCreatePixmap(d, w, 1, 1, 1); GC g = XCreateGC(d, e, 0, nullptr); XSetForeground(d, g, 0); XFillRectangle(d, e, g, 0, 0, 1, 1); XShapeCombineMask(d, w, ShapeInput, 0, 0, e, ShapeSet); XFreeGC(d, g); XFreePixmap(d, e); }
inline void spawnWeatherX11(std::vector<WeatherParticle> &ps, std::vector<int> &drifts, int mode, int sw, int sh, int snowSize, std::mt19937 &rng) {
    ps.clear(); drifts.assign(static_cast<size_t>(std::max(1, sw / 8 + 1)), 0);
    int count = (mode == 0) ? 0 : ((mode == 5) ? 55 : ((mode == 3) ? 130 : 95));
    static const int palS[4][3] = {{255, 183, 197}, {255, 209, 220}, {244, 154, 194}, {255, 228, 235}};
    static const int palF[3][3] = {{255, 240, 110}, {195, 255, 115}, {255, 205, 85}};
    static const int palP[4][3] = {{255, 92, 132}, {82, 212, 255}, {255, 224, 72}, {122, 242, 148}};
    for (int i = 0; i < count; ++i) {
        WeatherParticle p; p.x = static_cast<float>(rng() % std::max(1, sw)); p.y = static_cast<float>(rng() % std::max(1, sh)); p.phase = (rng() % 628) * 0.01f;
        if (mode == 4) { int k = rng() % 4; p.r = palS[k][0]; p.g = palS[k][1]; p.b = palS[k][2]; p.size = 5; p.vx = 0.4f; p.vy = 1.15f; }
        else if (mode == 5) { int k = rng() % 3; p.r = palF[k][0]; p.g = palF[k][1]; p.b = palF[k][2]; p.size = 4; p.vx = ((int)(rng() % 11) - 5) * 0.14f; p.vy = ((int)(rng() % 11) - 5) * 0.12f; }
        else if (mode == 2) { int k = rng() % 4; p.r = palP[k][0]; p.g = palP[k][1]; p.b = palP[k][2]; p.size = 5; p.vy = 1.9f; }
        else { p.r = 246; p.g = 250; p.b = 255; p.size = std::max(2, snowSize * 2); p.vy = 1.4f; }
        ps.push_back(p);
    }
}
inline void drawFxLayerX11(Display *d, Window fxWin, GC gc, Pixmap fxMask, GC maskGc, int sw, int sh, int effectMode, int trampScale, bool dayNight, bool celestials, float dayPhase, const std::vector<WeatherParticle> &ps, const std::vector<int> &drifts, const std::vector<YarnBallItem> &yarns, const std::vector<TrampolineItem> &tramps) {
    XSetForeground(d, maskGc, 0); XFillRectangle(d, fxMask, maskGc, 0, 0, sw, sh);
    XWindowAttributes fxWa{};
    bool argbOk = (XGetWindowAttributes(d, fxWin, &fxWa) != 0 && fxWa.depth == 32);
    if (!argbOk || (effectMode == 0 && yarns.empty() && tramps.empty() && !(dayNight && celestials))) { XUnmapWindow(d, fxWin); return; }
    XMapWindow(d, fxWin);
    XClearWindow(d, fxWin);
    auto put = [&](int x, int y, int w, int h, int r, int g, int b) { if (w <= 0 || h <= 0 || x + w <= 0 || y + h <= 0 || x >= sw || y >= sh) return; XSetForeground(d, gc, xRgb(r, g, b) | 0xFF000000UL); XFillRectangle(d, fxWin, gc, x, y, w, h); XSetForeground(d, maskGc, 1); XFillRectangle(d, fxMask, maskGc, x, y, w, h); };
    if (dayNight && celestials) { float s = std::sin(dayPhase); int cx = static_cast<int>((0.15f + 0.70f * (dayPhase / 6.283185f)) * sw); int bh = std::max(120, sh / 6); int cy = bh - static_cast<int>(std::abs(s) * bh * 0.7f); if (s >= 0.0f) put(cx - 14, cy - 14, 28, 28, 222, 232, 255); else put(cx - 16, cy - 16, 32, 32, 255, 224, 92); }
    if (effectMode == 3) for (size_t i = 0; i < drifts.size(); ++i) if (drifts[i] > 0) put(static_cast<int>(i * 8), sh - drifts[i], 8, drifts[i], 244, 248, 255);
    for (const auto &p : ps) { if (effectMode == 5 && std::sin(p.phase * 1.7f) < -0.25f) continue; put(static_cast<int>(p.x), static_cast<int>(p.y), p.size, p.size, p.r, p.g, p.b); }
    for (const auto &y : yarns) { int yx = static_cast<int>(y.x), yy = static_cast<int>(y.y); put(yx + 2, yy + 2, 20, 20, 224, 48, 72); put(yx + 4, yy + 4, 16, 4, 246, 94, 118); put(yx + 2, yy + 10, 20, 4, 168, 24, 46); }
    for (const auto &tr : tramps) { int tw = std::max(48, trampScale * 22); int tx = static_cast<int>(tr.x) - tw / 2; int ty = static_cast<int>(tr.y) + tr.squash; put(tx + 6, ty + 8, 6, 12, 148, 156, 170); put(tx + tw - 12, ty + 8, 6, 12, 148, 156, 170); put(tx, ty, tw, 8, 232, 62, 88); put(tx + 4, ty, tw - 8, 3, 248, 248, 252); }
    XShapeCombineMask(d, fxWin, ShapeBounding, 0, 0, fxMask, ShapeSet);
}
inline void drawMenuX11(Display *d, Window mw, GC gc, int skin, int eff, int cats, bool yarn, bool tramp, bool dn) {
    XSetForeground(d, gc, xRgb(28, 30, 38) | 0xFF000000UL); XFillRectangle(d, mw, gc, 0, 0, 270, 250);
    XSetForeground(d, gc, xRgb(92, 142, 238) | 0xFF000000UL); XDrawRectangle(d, mw, gc, 0, 0, 269, 249);
    std::vector<std::string> rows = {std::string(AppMeta::FullTitle) + " (M - close)", "1: Skin = " + std::to_string(skin), "2: Effect = " + std::to_string(eff), "3: Pet all (P)", "4: Add cat (" + std::to_string(cats) + ")", "5: Remove cat", std::string("6: Yarn (Y): ") + (yarn ? "ON" : "OFF"), std::string("7: Trampolines (T): ") + (tramp ? "ON" : "OFF"), std::string("8: Day/Night: ") + (dn ? "ON" : "OFF"), "0: Quit (Ctrl+Q)"};
    for (size_t i = 0; i < rows.size(); ++i) { XSetForeground(d, gc, (i == 0 ? xRgb(125, 178, 255) : xRgb(236, 238, 244)) | 0xFF000000UL); XDrawString(d, mw, gc, 12, 22 + static_cast<int>(i) * 23, rows[i].c_str(), static_cast<int>(rows[i].size())); }
}
#endif
