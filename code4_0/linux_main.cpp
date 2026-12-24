#ifndef _WIN32
#include "src/PlatformWinCompat.h"
#include "src/AppMeta.h"
#include "src/LinuxFxLayer.h"
#include "src/LinuxSettingsGui.h"
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/shape.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
struct ColorRGB { int r, g, b; };
struct CatPalette { ColorRGB body, accent, eyes; };
enum class PoseKind { Idle = 0, Walk, Blink, Jump, Fall, Sleep };
struct WinPlatform { Window win = 0; int left = 0, right = 0, top = 0, bottom = 0; bool isFloor = false; };
struct LinuxCat { float x = 160.0f, y = 160.0f, vx = 2.0f, vy = 0.0f, autoTargetX = 300.0f; Window targetRoof = 0; bool onGround = false, facingRight = true, sleeping = false; int blinkTimer = 140, aiTimer = 90, loveTimer = 0; CatPalette pal{}; };
struct LinuxCfg {
    bool followMouse = false, laserMode = false, stealCursorMode = false; int catCount = 1, scale = 3, catAlpha = 255, showHud = 1, allowSurfaceClimb = 1, skinIndex = 0, effectMode = 0, enableCatCollisions = 1, dayNightEnabled = 0, dayNightSpeed = 2, showCelestials = 1, sleepDelaySec = 25, trampolineMode = 0, trampolineCount = 2, trampolineScale = 3, snowSize = 2; bool yarnMode = false, autonomousLife = true; };
static int safeToInt(const std::string &s, int fb) { try { return std::stoi(s); } catch (...) { return fb; } }
static LinuxCfg loadFullConfig() {
    LinuxCfg cfg; std::ifstream in(AppMeta::ConfigFile); if (!in.is_open()) return cfg;
    if (in >> cfg.catCount >> cfg.scale >> cfg.catAlpha >> cfg.showHud >> cfg.allowSurfaceClimb >> cfg.skinIndex) {
        cfg.catCount = std::clamp(cfg.catCount, 0, 50); cfg.scale = std::clamp(cfg.scale, 2, 10); cfg.catAlpha = std::clamp(cfg.catAlpha, 25, 255); cfg.skinIndex = std::clamp(cfg.skinIndex, 0, 9);
    }
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find(61); if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        if (k == "effectMode") cfg.effectMode = std::clamp(safeToInt(v, 0), 0, 5);
        else if (k == "enableCatCollisions") cfg.enableCatCollisions = safeToInt(v, 1) ? 1 : 0;
        else if (k == "dayNightEnabled") cfg.dayNightEnabled = safeToInt(v, 0) ? 1 : 0;
        else if (k == "dayNightSpeed") cfg.dayNightSpeed = std::clamp(safeToInt(v, 2), 1, 20);
        else if (k == "showCelestials") cfg.showCelestials = safeToInt(v, 1) ? 1 : 0;
        else if (k == "sleepDelaySec") cfg.sleepDelaySec = std::clamp(safeToInt(v, 25), 5, 600);
        else if (k == "trampolineMode") cfg.trampolineMode = safeToInt(v, 0) ? 1 : 0;
        else if (k == "trampolineCount") cfg.trampolineCount = std::clamp(safeToInt(v, 2), 1, 8);
        else if (k == "trampolineScale") cfg.trampolineScale = std::clamp(safeToInt(v, 3), 2, 6);
        else if (k == "snowSize") cfg.snowSize = std::clamp(safeToInt(v, 2), 1, 5);
    }
    return cfg;
}
static void saveFullConfig(const LinuxCfg &cfg) {
    std::ofstream out(AppMeta::ConfigFile);
    if (!out.is_open()) return;
    out << cfg.catCount << std::endl;
    out << cfg.scale << std::endl;
    out << cfg.catAlpha << std::endl;
    out << cfg.showHud << std::endl;
    out << cfg.allowSurfaceClimb << std::endl;
    out << cfg.skinIndex << std::endl;
    out << "effectMode=" << cfg.effectMode << std::endl;
    out << "enableCatCollisions=" << cfg.enableCatCollisions << std::endl;
    out << "dayNightEnabled=" << cfg.dayNightEnabled << std::endl;
    out << "dayNightSpeed=" << cfg.dayNightSpeed << std::endl;
    out << "showCelestials=" << cfg.showCelestials << std::endl;
    out << "sleepDelaySec=" << cfg.sleepDelaySec << std::endl;
    out << "trampolineMode=" << cfg.trampolineMode << std::endl;
    out << "trampolineCount=" << cfg.trampolineCount << std::endl;
    out << "trampolineScale=" << cfg.trampolineScale << std::endl;
    out << "snowSize=" << cfg.snowSize << std::endl;
}
static bool isNormalAppWindow(Display *d, Window w) {
    Atom wt = XInternAtom(d, "_NET_WM_WINDOW_TYPE", True);
    if (wt == None) return true;
    Atom aDesk = XInternAtom(d, "_NET_WM_WINDOW_TYPE_DESKTOP", True);
    Atom aDock = XInternAtom(d, "_NET_WM_WINDOW_TYPE_DOCK", True);
    Atom type = None; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = nullptr;
    if (XGetWindowProperty(d, w, wt, 0, 8, False, XA_ATOM, &type, &fmt, &n, &after, &data) == Success && data) {
        Atom *atoms = reinterpret_cast<Atom *>(data);
        bool skip = false;
        for (unsigned long i = 0; i < n; ++i) if (atoms[i] == aDesk || atoms[i] == aDock) skip = true;
        XFree(data);
        return !skip;
    }
    return true;
}
static std::vector<WinPlatform> queryX11Platforms(Display *d, int sw, int sh, const std::vector<Window> &ignore) {
    std::vector<WinPlatform> out;
    out.push_back({0, -500, sw + 500, sh, sh + 200, true});
    Window rr = 0, pr = 0, *ch = nullptr; unsigned int n = 0;
    if (XQueryTree(d, DefaultRootWindow(d), &rr, &pr, &ch, &n) && ch) {
        for (unsigned int i = 0; i < n; ++i) {
            Window w = ch[i];
            if (std::find(ignore.begin(), ignore.end(), w) != ignore.end()) continue;
            XWindowAttributes wa{};
            if (!XGetWindowAttributes(d, w, &wa) || wa.map_state != IsViewable || wa.override_redirect) continue;
            if (wa.width < 160 || wa.width >= sw - 40 || wa.height < 100 || wa.y < 28 || wa.y > sh - 140) continue;
            if (!isNormalAppWindow(d, w)) continue;
            out.push_back({w, wa.x, wa.x + wa.width, wa.y, wa.y + wa.height, false});
        }
        XFree(ch);
    }
    return out;
}
static void drawCatX11(Display *d, Window win, GC gc, Pixmap mask, GC maskGc, int total, int style, PoseKind pose, bool flipX, const CatPalette &pal, int seed, bool isControlled, bool hasLove, int catAlpha) {
    XSetForeground(d, maskGc, 0); XFillRectangle(d, mask, maskGc, 0, 0, static_cast<unsigned int>(total), static_cast<unsigned int>(total));
    XSetForeground(d, gc, 0); XClearWindow(d, win);
    double now = static_cast<double>(GetTickCount64()) * 0.001;
    double phase = now * 4.8 + static_cast<double>(seed & 511) * 0.012;
    bool isMoving = (pose == PoseKind::Walk || pose == PoseKind::Jump || pose == PoseKind::Fall);
    double breathY = isMoving ? (1.0 + 0.032 * std::sin(phase)) : 1.0;
    double bottomY = static_cast<double>(total);
    int stepPx = (pose == PoseKind::Walk) ? static_cast<int>(std::lround(std::sin(now * 12.0) * 1.3)) : 0;
    int tailDy = isMoving ? static_cast<int>(std::lround(std::sin(phase * 1.4) * 1.1)) : 0;
    auto part = [&](int lx, int ly, int lw, int lh, int r, int g, int b) {
        if (lw <= 0 || lh <= 0) return;
        int px = flipX ? (32 - lx - lw) : lx;
        int x0 = (px * total) / 32, x1 = ((px + lw) * total) / 32;
        double f0 = (32.0 - static_cast<double>(ly)) * (static_cast<double>(total) / 32.0) * breathY;
        double f1 = (32.0 - static_cast<double>(ly + lh)) * (static_cast<double>(total) / 32.0) * breathY;
        int y0 = static_cast<int>(std::lround(bottomY - f0)), y1 = static_cast<int>(std::lround(bottomY - f1));
        unsigned int rw = static_cast<unsigned int>(std::max(1, x1 - x0)), rh = static_cast<unsigned int>(std::max(1, y1 - y0));
        XSetForeground(d, gc, xRgb(r, g, b) | (static_cast<unsigned long>(std::clamp(catAlpha, 25, 255)) << 24)); XFillRectangle(d, win, gc, x0, y0, rw, rh);
        XSetForeground(d, maskGc, 1); XFillRectangle(d, mask, maskGc, x0, y0, rw, rh);
    };
    int br = pal.body.r, bg = pal.body.g, bb = pal.body.b;
    int sr = br - 24, sg = bg - 24, sb = bb - 24, mr = br - 48, mg = bg - 48, mb = bb - 48;
    int ar = pal.accent.r, ag = pal.accent.g, ab = pal.accent.b;
    int hy = (pose == PoseKind::Sleep) ? 5 : (pose == PoseKind::Jump ? -2 : 0);
    int bodyY = 10 + hy, bodyH = (pose == PoseKind::Sleep) ? 19 : 16;
    part(25, 21 + hy, 4, 2, br, bg, bb); part(28, 19 + hy + tailDy, 3, 2, br, bg, bb); part(2, 20 + hy, 2, 2, br, bg, bb);
    if (style != 8 && style != 6) { part(4, bodyY - 4, 5, 4, br, bg, bb); part(5, bodyY - 3, 3, 3, 240, 152, 178); part(19, bodyY - 4, 5, 4, br, bg, bb); part(20, bodyY - 3, 3, 3, 240, 152, 178); }
    part(4, bodyY, 20, bodyH, br, bg, bb); part(4, bodyY + bodyH - 3, 20, 3, sr, sg, sb);
    part(11, bodyY + 2, 1, 3, mr, mg, mb); part(16, bodyY + 2, 1, 3, mr, mg, mb);
    int eyeY = bodyY + 6;
    if (pose == PoseKind::Blink || pose == PoseKind::Sleep) { part(7, eyeY + 2, 4, 1, 18, 22, 28); part(17, eyeY + 2, 4, 1, 18, 22, 28); }
    else { part(7, eyeY, 4, 4, 18, 22, 28); part(17, eyeY, 4, 4, 18, 22, 28); }
    part(10, eyeY + 4, 8, 1, ar, ag, ab); part(13, eyeY + 4, 2, 1, 244, 148, 174);
    if (pose != PoseKind::Sleep) { int l1 = std::max(0, stepPx), l2 = std::max(0, -stepPx); part(5, 26 - l1, 4, 6 + l1, br, bg, bb); part(12, 26 - l2, 4, 6 + l2, br, bg, bb); part(19, 26 - l1, 4, 6 + l1, br, bg, bb); }
    int redR = 204, redG = 28, redB = 34, furR = 248, furG = 248, furB = 252;
    if (style == 8) { part(4, bodyY - 4, 20, 3, redR, redG, redB); part(19, bodyY - 6, 6, 2, redR, redG, redB); part(24, bodyY - 6, 3, 3, furR, furG, furB); part(4, bodyY - 1, 20, 2, furR, furG, furB); part(3, bodyY + 11, 22, 3, redR, redG, redB); part(19, bodyY + 12, 1, 1, furR, furG, furB); part(18, bodyY + 14, 4, 5, redR, redG, redB); part(18, bodyY + 19, 4, 2, furR, furG, furB); }
    else if (style == 1) { part(7, bodyY - 6, 14, 2, 248, 204, 56); part(7, bodyY - 8, 2, 2, 248, 204, 56); part(13, bodyY - 9, 2, 3, 248, 204, 56); part(19, bodyY - 8, 2, 2, 248, 204, 56); part(13, bodyY - 6, 2, 1, 224, 40, 68); }
    else if (style == 2) { part(6, eyeY, 16, 4, 34, 226, 248); part(8, eyeY + 1, 5, 1, 215, 252, 255); }
    else if (style == 3) { part(4, bodyY + 2, 20, 3, redR, redG, redB); part(11, bodyY + 2, 6, 3, 204, 212, 224); part(1, bodyY + 3, 3, 2, redR, redG, redB); part(24, bodyY + 3, 3, 2, redR, redG, redB); }
    else if (style == 4) { part(4, bodyY + 4, 3, 2, mr, mg, mb); part(4, bodyY + 8, 4, 2, mr, mg, mb); part(20, bodyY + 4, 4, 2, mr, mg, mb); part(21, bodyY + 8, 3, 2, mr, mg, mb); part(26, 21 + hy, 2, 2, mr, mg, mb); part(29, 19 + hy + tailDy, 1, 2, mr, mg, mb); part(10, bodyY + 12, 8, 4, ar, ag, ab); part(4, bodyY + 11, 20, 2, 168, 48, 52); part(13, bodyY + 12, 2, 2, 248, 204, 56); }
    else if (style == 5) { part(3, bodyY - 1, 22, 1, 232, 238, 248); part(3, bodyY, 1, 11, 232, 238, 248); part(24, bodyY, 1, 11, 232, 238, 248); }
    else if (style == 6) { part(1, bodyY - 1, 26, 2, 86, 56, 182); part(6, bodyY - 5, 16, 4, 98, 66, 204); part(11, bodyY - 9, 8, 4, 98, 66, 204); part(6, bodyY - 2, 16, 1, 250, 212, 68); }
    else if (style == 7) { part(4, bodyY - 2, 20, 3, 184, 32, 42); part(4, bodyY + 5, 20, 1, 18, 22, 28); part(7, eyeY, 5, 4, 18, 22, 28); }
    else if (style == 9) { part(9, bodyY - 6, 10, 2, 246, 86, 158); part(11, bodyY - 8, 6, 2, 72, 218, 252); part(13, bodyY - 10, 2, 2, 252, 220, 68); }
    if (isControlled) { part(12, 0, 4, 2, 255, 215, 70); part(13, 2, 2, 2, 255, 215, 70); }
    if (hasLove) { part(11, 1, 2, 2, 244, 64, 102); part(15, 1, 2, 2, 244, 64, 102); part(11, 3, 6, 2, 244, 64, 102); part(13, 5, 2, 1, 244, 64, 102); }
    XShapeCombineMask(d, win, ShapeBounding, 0, 0, mask, ShapeSet);
}
int main() {
    Display *d = LinuxCompat::display(); if (!d) return 1;
    LinuxCfg cfg = loadFullConfig(); int total = std::max(32, cfg.scale * 16);
    int scr = DefaultScreen(d), sw = DisplayWidth(d, scr), sh = DisplayHeight(d, scr);
    static const CatPalette pals[6] = {{{238, 148, 66}, {255, 240, 215}, {72, 185, 92}}, {{44, 46, 56}, {245, 246, 250}, {242, 204, 72}}, {{242, 244, 248}, {214, 222, 236}, {88, 174, 245}}, {{118, 124, 138}, {226, 230, 238}, {245, 198, 68}}, {{242, 218, 178}, {255, 248, 236}, {92, 178, 225}}, {{128, 86, 58}, {238, 222, 198}, {112, 212, 108}}};
    std::random_device rd; std::mt19937 rng(rd() ^ static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::vector<LinuxCat> cats; std::vector<Window> wins; std::vector<Pixmap> masks;
    std::vector<YarnBallItem> yarns; std::vector<TrampolineItem> tramps;
    std::vector<WeatherParticle> particles; std::vector<int> drifts;
    XVisualInfo vinfo{};
    bool hasArgb = (XMatchVisualInfo(d, scr, 32, TrueColor, &vinfo) != 0);
    XSetWindowAttributes attrs{};
    attrs.override_redirect = True;
    if (hasArgb) {
        attrs.colormap = XCreateColormap(d, DefaultRootWindow(d), vinfo.visual, AllocNone);
        attrs.background_pixel = 0;
        attrs.border_pixel = 0;
    }
    int winDepth = hasArgb ? 32 : CopyFromParent;
    Visual *winVis = hasArgb ? vinfo.visual : CopyFromParent;
    unsigned long winMask = CWOverrideRedirect | (hasArgb ? (CWColormap | CWBackPixel | CWBorderPixel) : 0);
    Pixmap tmpMask = XCreatePixmap(d, DefaultRootWindow(d), static_cast<unsigned int>(total), static_cast<unsigned int>(total), 1);
    GC maskGc = XCreateGC(d, tmpMask, 0, nullptr); XFreePixmap(d, tmpMask);
    Window fxWin = XCreateWindow(d, DefaultRootWindow(d), 0, 0, static_cast<unsigned int>(sw), static_cast<unsigned int>(sh), 0, winDepth, InputOutput, winVis, winMask, &attrs);
    Pixmap fxMask = XCreatePixmap(d, fxWin, static_cast<unsigned int>(sw), static_cast<unsigned int>(sh), 1);
    GC gc = XCreateGC(d, fxWin, 0, nullptr);
    setClickThroughX11(d, fxWin);
    Window menuWin = XCreateWindow(d, DefaultRootWindow(d), 28, 28, 480, 468, 0, winDepth, InputOutput, winVis, winMask, &attrs);
    bool menuOpen = false, prevM = false, menuDrag = false; int menuX = 28, menuY = 28, menuDragDx = 0, menuDragDy = 0; float dayPhase = 0.0f;
    auto addCat = [&]() { if (cats.size() >= 50) return; Window w = XCreateWindow(d, DefaultRootWindow(d), 0, 0, static_cast<unsigned int>(total), static_cast<unsigned int>(total), 0, winDepth, InputOutput, winVis, winMask, &attrs); Pixmap m = XCreatePixmap(d, w, static_cast<unsigned int>(total), static_cast<unsigned int>(total), 1); XMapRaised(d, w); wins.push_back(w); masks.push_back(m); LinuxCat c; c.x = static_cast<float>(80 + (rng() % std::max(1, sw - total - 160))); c.y = static_cast<float>(sh - total); c.autoTargetX = c.x; c.vx = (rng() % 2 == 0 ? 1.8f : -1.8f); c.facingRight = (c.vx > 0.0f); c.onGround = true; c.pal = pals[rng() % 6]; cats.push_back(c); };
    auto removeCat = [&]() { if (cats.empty()) return; XFreePixmap(d, masks.back()); XDestroyWindow(d, wins.back()); masks.pop_back(); wins.pop_back(); cats.pop_back(); };
    for (int i = 0; i < std::max(1, cfg.catCount); ++i) addCat();
    spawnWeatherX11(particles, drifts, cfg.effectMode, sw, sh, cfg.snowSize, rng);
    if (cfg.trampolineMode) for (int ti = 0; ti < cfg.trampolineCount; ++ti) tramps.push_back({static_cast<float>(180 + ti * 260), static_cast<float>(sh - 56), 0});
    int controlledIdx = -1, draggedIdx = -1, frame = 0;
    bool prevTab = false, prevLmb = false, prevRmb = false, prevE = false, prevS = false, prevP = false, prevY = false, prevT = false;
    std::vector<WinPlatform> platforms; bool running = true;
    while (running) {
        if ((GetAsyncKeyState(81) & 0x8000) && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) running = false;
        if (frame % 30 == 0) { std::vector<Window> ig = wins; ig.push_back(fxWin); ig.push_back(menuWin); platforms = queryX11Platforms(d, sw, sh, ig); }
        ++frame; if (cfg.dayNightEnabled) dayPhase = std::fmod(dayPhase + 0.0004f * cfg.dayNightSpeed, 6.283185f);
        auto edge = [&](int vk, bool &pr) { bool cu = (GetAsyncKeyState(vk) & 0x8000) != 0; bool h = cu && !pr; pr = cu; return h; };
        bool hkChord = ((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0) && ((GetAsyncKeyState(VK_MENU) & 0x8000) != 0) && ((GetAsyncKeyState(65) & 0x8000) != 0);
        static bool prev1 = false, prev2 = false, prev3 = false, prev4 = false, prev5 = false, prev6 = false, prevT2 = false, prevRight = false, prevLeft = false, prevUp = false, prevDown = false, prevEnd = false;
        static bool prevFollowK = false, prevLaserK = false, prevStealK = false;
        if (hkChord && edge(49, prevFollowK)) { cfg.followMouse = !cfg.followMouse; if (cfg.followMouse) { cfg.autonomousLife = false; cfg.laserMode = false; } else { cfg.autonomousLife = true; } }
        if (hkChord && edge(55, prevLaserK)) { cfg.laserMode = !cfg.laserMode; if (cfg.laserMode) { cfg.followMouse = false; cfg.autonomousLife = false; } else { cfg.autonomousLife = true; } }
        if (hkChord && edge(57, prevStealK)) { cfg.stealCursorMode = !cfg.stealCursorMode; }
        if (hkChord && edge(50, prev2)) { cfg.yarnMode = !cfg.yarnMode; yarns.clear(); if (cfg.yarnMode) for (size_t yi = 0; yi < cats.size(); ++yi) yarns.push_back({cats[yi].x + 60.0f, cats[yi].y, 2.4f, -3.0f}); }
        if (hkChord && edge(51, prev3)) { cfg.autonomousLife = !cfg.autonomousLife; }
        if (hkChord && edge(52, prev4)) { cfg.allowSurfaceClimb = cfg.allowSurfaceClimb ? 0 : 1; saveFullConfig(cfg); }
        if (hkChord && edge(53, prev5)) { cfg.skinIndex = (cfg.skinIndex + 1) % 10; saveFullConfig(cfg); }
        if (hkChord && edge(54, prev6)) { cfg.effectMode = (cfg.effectMode + 1) % 6; spawnWeatherX11(particles, drifts, cfg.effectMode, sw, sh, cfg.snowSize, rng); saveFullConfig(cfg); }
        if (hkChord && edge(56, prev1)) { cfg.enableCatCollisions = cfg.enableCatCollisions ? 0 : 1; saveFullConfig(cfg); }
        if (hkChord && edge(84, prevT2)) { cfg.trampolineMode = cfg.trampolineMode ? 0 : 1; tramps.clear(); if (cfg.trampolineMode) for (int ti = 0; ti < cfg.trampolineCount; ++ti) tramps.push_back({static_cast<float>(180 + ti * 260), static_cast<float>(sh - 16), 0}); saveFullConfig(cfg); }
        if (hkChord && edge(VK_RIGHT, prevRight)) { addCat(); cfg.catCount = static_cast<int>(cats.size()); saveFullConfig(cfg); }
        if (hkChord && edge(VK_LEFT, prevLeft)) { removeCat(); cfg.catCount = static_cast<int>(cats.size()); saveFullConfig(cfg); }
        if (hkChord && edge(VK_UP, prevUp)) { cfg.scale = std::clamp(cfg.scale + 1, 2, 10); total = std::max(32, cfg.scale * 16); saveFullConfig(cfg); }
        if (hkChord && edge(VK_DOWN, prevDown)) { cfg.scale = std::clamp(cfg.scale - 1, 2, 10); total = std::max(32, cfg.scale * 16); saveFullConfig(cfg); }
        if (hkChord && edge(35, prevEnd)) { running = false; }
        if (edge(69, prevE) && hkChord) { cfg.effectMode = (cfg.effectMode + 1) % 6; spawnWeatherX11(particles, drifts, cfg.effectMode, sw, sh, cfg.snowSize, rng); saveFullConfig(cfg); }
        if (edge(83, prevS) && hkChord) { cfg.skinIndex = (cfg.skinIndex + 1) % 10; saveFullConfig(cfg); }
        if (edge(80, prevP) && hkChord) { for (auto &c : cats) { c.sleeping = false; c.loveTimer = 90; if (c.onGround) { c.vy = -5.5f; c.onGround = false; } } }
        if (edge(89, prevY) && hkChord) { cfg.yarnMode = !cfg.yarnMode; yarns.clear(); if (cfg.yarnMode) for (size_t yi = 0; yi < cats.size(); ++yi) yarns.push_back({cats[yi].x + 60.0f, cats[yi].y, 2.4f, -3.0f}); }
        if (edge(84, prevT) && hkChord) { cfg.trampolineMode = cfg.trampolineMode ? 0 : 1; tramps.clear(); if (cfg.trampolineMode) for (int ti = 0; ti < cfg.trampolineCount; ++ti) tramps.push_back({static_cast<float>(180 + ti * 260), static_cast<float>(sh - 56), 0}); saveFullConfig(cfg); }
        if (edge(9, prevTab) && hkChord) { controlledIdx = cats.empty() ? -1 : ((controlledIdx + 1) >= static_cast<int>(cats.size()) ? -1 : (controlledIdx + 1)); }
        if (edge(77, prevM) && hkChord) { menuOpen = !menuOpen; if (menuOpen) XMapRaised(d, menuWin); else XUnmapWindow(d, menuWin); }
        POINT cur{}; GetCursorPos(&cur);
        Window _rr = 0, _cr = 0; int _rx = 0, _ry = 0, _wx = 0, _wy = 0; unsigned int _mask = 0;
        XQueryPointer(d, DefaultRootWindow(d), &_rr, &_cr, &_rx, &_ry, &_wx, &_wy, &_mask);
        bool rawLmb = (_mask & Button1Mask) != 0;
        if (menuOpen && rawLmb && !menuDrag && _rx >= menuX && _rx <= menuX + 440 && _ry >= menuY && _ry <= menuY + 38) { menuDrag = true; menuDragDx = _rx - menuX; menuDragDy = _ry - menuY; }
        if (menuOpen) { XWindowAttributes _mwa{}; if (XGetWindowAttributes(d, menuWin, &_mwa)) { menuX = _mwa.x; menuY = _mwa.y; } }
        static bool prevRawLmb = false;
        bool rawClick = rawLmb && !prevRawLmb;
        prevRawLmb = rawLmb;
        if (menuOpen && rawClick && _rx >= menuX + 436 && _rx <= menuX + 480 && _ry >= menuY && _ry <= menuY + 36) { menuOpen = false; menuDrag = false; XUnmapWindow(d, menuWin); }
        if (!rawLmb) menuDrag = false;
        if (menuOpen && menuDrag) { menuX = std::clamp(_rx - menuDragDx, 0, std::max(0, sw - 480)); menuY = std::clamp(_ry - menuDragDy, 0, std::max(0, sh - 468)); XMoveWindow(d, menuWin, menuX, menuY); XRaiseWindow(d, menuWin); }
        bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0, rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        int _mlx = 0, _mly = 0; Window _mch = 0;
        if (menuOpen && rawClick && XTranslateCoordinates(d, DefaultRootWindow(d), menuWin, _rx, _ry, &_mlx, &_mly, &_mch) && _mlx >= 0 && _mlx <= 480 && _mly >= 0 && _mly <= 468) {
            int lx = _mlx, ly = _mly; menuDrag = false; XRaiseWindow(d, menuWin);
            if (lx >= 436 && ly <= 36) { menuOpen = false; menuDrag = false; XUnmapWindow(d, menuWin); }
            else if (ly >= 420 && ly <= 450 && lx < 138) { for (auto &c : cats) { c.sleeping = false; c.loveTimer = 90; if (c.onGround) { c.vy = -5.5f; c.onGround = false; } } }
            else if (ly >= 420 && ly <= 450 && lx >= 146 && lx <= 270) { running = false; }
            else if (ly >= 46 && ly < 410 && lx >= 206 && lx <= 266) {
                int row = (ly - 46) / 28, delta = (lx >= 238) ? 1 : -1;
                if (row == 0) { if (delta > 0) addCat(); else removeCat(); cfg.catCount = static_cast<int>(cats.size()); saveFullConfig(cfg); }
                else if (row == 1) { cfg.scale = std::clamp(cfg.scale + delta, 2, 10); total = std::max(32, cfg.scale * 16); for (size_t wi = 0; wi < wins.size(); ++wi) { XResizeWindow(d, wins[wi], total, total); XFreePixmap(d, masks[wi]); masks[wi] = XCreatePixmap(d, wins[wi], total, total, 1); cats[wi].y = std::min(cats[wi].y, static_cast<float>(sh - total)); cats[wi].vy = 0.0f; cats[wi].onGround = true; } saveFullConfig(cfg); }
                else if (row == 2) { cfg.catAlpha = std::clamp(cfg.catAlpha + delta * 15, 25, 255); saveFullConfig(cfg); }
                else if (row == 3) { cfg.skinIndex = (cfg.skinIndex + delta + 10) % 10; saveFullConfig(cfg); }
                else if (row == 4) { cfg.effectMode = (cfg.effectMode + delta + 6) % 6; spawnWeatherX11(particles, drifts, cfg.effectMode, sw, sh, cfg.snowSize, rng); saveFullConfig(cfg); }
                else if (row == 5) { cfg.yarnMode = !cfg.yarnMode; yarns.clear(); if (cfg.yarnMode) for (size_t yi = 0; yi < cats.size(); ++yi) yarns.push_back({cats[yi].x + 60.0f, cats[yi].y, 2.4f, -3.0f}); }
                else if (row == 6) { cfg.trampolineMode = cfg.trampolineMode ? 0 : 1; tramps.clear(); if (cfg.trampolineMode) for (int ti = 0; ti < cfg.trampolineCount; ++ti) tramps.push_back({static_cast<float>(180 + ti * 260), static_cast<float>(sh - 16), 0}); saveFullConfig(cfg); }
                else if (row == 7) { cfg.allowSurfaceClimb = cfg.allowSurfaceClimb ? 0 : 1; saveFullConfig(cfg); }
                else if (row == 8) { cfg.enableCatCollisions = cfg.enableCatCollisions ? 0 : 1; saveFullConfig(cfg); }
                else if (row == 9) { cfg.dayNightEnabled = cfg.dayNightEnabled ? 0 : 1; saveFullConfig(cfg); }
                else if (row == 10) { cfg.followMouse = !cfg.followMouse; if (cfg.followMouse) { cfg.autonomousLife = false; cfg.laserMode = false; } else { cfg.autonomousLife = true; } }
                else if (row == 11) { cfg.laserMode = !cfg.laserMode; if (cfg.laserMode) { cfg.followMouse = false; cfg.autonomousLife = false; } else { cfg.autonomousLife = true; } }
                else if (row == 12) { cfg.stealCursorMode = !cfg.stealCursorMode; }
            }
        }
        bool hasCtrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        bool hasAlt = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
        bool hasShift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        bool hasA = (GetAsyncKeyState(65) & 0x8000) != 0;
        bool chord = hasCtrl && ((hasAlt && hasA) || hasShift);
        if (rmb && !prevRmb) for (int ci = static_cast<int>(cats.size()) - 1; ci >= 0; --ci) { LinuxCat &c = cats[static_cast<size_t>(ci)]; if (cur.x >= c.x - 8 && cur.x <= c.x + total + 8 && cur.y >= c.y - 8 && cur.y <= c.y + total + 8) { controlledIdx = (controlledIdx == ci) ? -1 : ci; c.sleeping = false; c.loveTimer = 35; break; } }
        if (lmb && !prevLmb && !menuOpen) for (int ci = static_cast<int>(cats.size()) - 1; ci >= 0; --ci) { LinuxCat &c = cats[static_cast<size_t>(ci)]; if (cur.x >= c.x - 8 && cur.x <= c.x + total + 8 && cur.y >= c.y - 8 && cur.y <= c.y + total + 8) { draggedIdx = ci; break; } }
        if (!lmb) draggedIdx = -1; prevLmb = lmb; prevRmb = rmb;
        for (auto &y : yarns) { y.vy += 0.45f; y.x += y.vx; y.y += y.vy; if (y.x < 0.0f || y.x > sw - 24.0f) y.vx = -y.vx; if (y.y >= sh - 64.0f) { y.y = static_cast<float>(sh - 64); y.vy = -std::abs(y.vy) * 0.72f; } }
        for (auto &tr : tramps) if (tr.squash > 0) --tr.squash;
        for (auto &p : particles) { p.phase += 0.05f; p.x += p.vx + ((cfg.effectMode == 5) ? 0.0f : std::sin(p.phase) * ((cfg.effectMode == 2 || cfg.effectMode == 4) ? 1.45f : 0.7f)); p.y += p.vy + ((cfg.effectMode == 5) ? std::sin(p.phase) * 0.25f : 0.0f); if (p.x < 0.0f) p.x += sw; if (p.x >= sw) p.x -= sw; if (p.y > sh) { if (cfg.effectMode == 3 && !drifts.empty()) { size_t bi = static_cast<size_t>(std::clamp(static_cast<int>(p.x) / 8, 0, static_cast<int>(drifts.size()) - 1)); if (drifts[bi] < 42) drifts[bi] += 1; } p.y = -8.0f; p.x = static_cast<float>(rng() % std::max(1, sw)); } }
        for (size_t i = 0; i < cats.size(); ++i) {
            LinuxCat &c = cats[i]; if (c.loveTimer > 0) --c.loveTimer;
            if (static_cast<int>(i) == draggedIdx) { c.vx = (static_cast<float>(cur.x) - total * 0.5f - c.x) * 0.45f; c.vy = (static_cast<float>(cur.y) - total * 0.35f - c.y) * 0.45f; c.x += c.vx; c.y += c.vy; c.onGround = false; c.sleeping = false; }
            else {
                if (static_cast<int>(i) == controlledIdx) { int dir = ((GetAsyncKeyState(VK_RIGHT) & 0x8000) || (GetAsyncKeyState(68) & 0x8000) ? 1 : 0) - ((GetAsyncKeyState(VK_LEFT) & 0x8000) || (GetAsyncKeyState(65) & 0x8000) ? 1 : 0); c.sleeping = false; c.vx = static_cast<float>(dir) * 4.0f; if (dir != 0) c.facingRight = (dir > 0); if (((GetAsyncKeyState(VK_UP) & 0x8000) || (GetAsyncKeyState(87) & 0x8000) || (GetAsyncKeyState(VK_SPACE) & 0x8000)) && c.onGround) { c.vy = -11.5f; c.onGround = false; } }
                else if (cfg.yarnMode && i < yarns.size()) { c.sleeping = false; c.vx = std::clamp((yarns[i].x - c.x) * 0.08f, -3.5f, 3.5f); if (std::abs(c.vx) > 0.2f) c.facingRight = (c.vx > 0.0f); }
                else if (cfg.followMouse || cfg.laserMode || cfg.stealCursorMode) { c.sleeping = false; float cx = c.x + total * 0.5f, dx = static_cast<float>(cur.x) - cx; float spd = cfg.laserMode ? 4.2f : (cfg.stealCursorMode ? 3.4f : 2.6f); if (std::abs(dx) > 10.0f) { c.vx = std::clamp(dx * 0.09f, -spd, spd); c.facingRight = (c.vx > 0.0f); } else { c.vx = 0.0f; } if (c.onGround && static_cast<float>(cur.y) < c.y - total * 0.6f && std::abs(dx) < total * 2.2f) { c.vy = -11.5f; c.onGround = false; } if (cfg.stealCursorMode && std::abs(dx) < total * 0.55f && std::abs(static_cast<float>(cur.y) - (c.y + total * 0.5f)) < total * 0.55f) { int nx = std::clamp(static_cast<int>(c.x + (c.facingRight ? total : 0)), 8, sw - 8); int ny = std::clamp(static_cast<int>(c.y + total * 0.5f), 8, sh - 8); XWarpPointer(d, None, DefaultRootWindow(d), 0, 0, 0, 0, nx, ny); } } else if (cfg.autonomousLife) { float catCenterX = c.x + total * 0.5f, catBottomY = c.y + total; float curDist = std::hypot(static_cast<float>(cur.x) - catCenterX, static_cast<float>(cur.y) - catBottomY); if (curDist < static_cast<float>(total) * 3.2f && (rng() % 90 == 0)) { c.sleeping = false; c.autoTargetX = static_cast<float>(cur.x); c.aiTimer = 65; } if (--c.aiTimer <= 0) { int nearestIdx = -1; float nearestDist = 1e9f; bool friendSleeping = false; for (size_t j = 0; j < cats.size(); ++j) { if (j == i) continue; float d = std::abs((cats[j].x + total * 0.5f) - catCenterX) + std::abs(cats[j].y - c.y); if (d < nearestDist) { nearestDist = d; nearestIdx = static_cast<int>(j); friendSleeping = cats[j].sleeping; } } int action = static_cast<int>(rng() % 12); if (c.onGround && (action < 2 || (friendSleeping && nearestDist < total * 2.2f && action < 6))) { c.sleeping = true; c.vx = 0.0f; c.aiTimer = 170 + static_cast<int>(rng() % 220); } else if (action < 6 && nearestIdx >= 0) { c.sleeping = false; auto &fr = cats[static_cast<size_t>(nearestIdx)]; c.autoTargetX = fr.x + total * 0.5f; c.aiTimer = 95 + static_cast<int>(rng() % 60); if (std::abs(catCenterX - c.autoTargetX) < total * 1.25f && std::abs(fr.y - c.y) < total) { c.loveTimer = 55; fr.loveTimer = 55; if (c.onGround && !fr.sleeping && (rng() % 2 == 0)) { c.vy = -11.5f * 0.85f; c.onGround = false; } } } else if (action < 9 && platforms.size() > 1) { c.sleeping = false; std::vector<size_t> roofs; for (size_t bi = 0; bi < platforms.size(); ++bi) if (!platforms[bi].isFloor) roofs.push_back(bi); if (!roofs.empty()) { const auto &rf = platforms[roofs[rng() % roofs.size()]]; int rw = std::max(1, rf.right - rf.left); c.autoTargetX = static_cast<float>(rf.left + static_cast<int>(rng() % rw)); c.aiTimer = 130 + static_cast<int>(rng() % 110); if (c.onGround && c.y + total > rf.top + 8) { c.vy = -11.5f; c.onGround = false; } } else { c.autoTargetX = static_cast<float>(total + (rng() % std::max(1, sw - total * 2))); c.aiTimer = 110 + static_cast<int>(rng() % 130); } } else { c.sleeping = false; c.autoTargetX = static_cast<float>(total + (rng() % std::max(1, sw - total * 2))); c.aiTimer = 110 + static_cast<int>(rng() % 130); } } if (!c.sleeping) { float dx = c.autoTargetX - catCenterX; if (std::abs(dx) > 10.0f) { c.vx = (dx > 0.0f) ? 1.85f : -1.85f; c.facingRight = (c.vx > 0.0f); } else { c.vx = 0.0f; } } }
                float prevB = c.y + total; c.vy += 0.55f; c.x += c.vx; c.y += c.vy; c.onGround = false; float newB = c.y + total;
                for (const auto &pl : platforms) if (c.x + total * 0.85f >= pl.left && c.x + total * 0.15f <= pl.right && c.vy >= 0.0f && prevB <= pl.top + 14.0f && newB >= pl.top - 2.0f) { c.y = static_cast<float>(pl.top - total); c.vy = 0.0f; c.onGround = true; if (!pl.isFloor && static_cast<int>(i) != controlledIdx) { float minRoofX = static_cast<float>(pl.left); float maxRoofX = static_cast<float>(std::max(pl.left, pl.right - total)); if (c.x <= minRoofX) { c.x = minRoofX; if (c.vx < 0.0f) c.vx = 0.0f; c.autoTargetX = std::max(c.autoTargetX, minRoofX + 4.0f); } if (c.x >= maxRoofX) { c.x = maxRoofX; if (c.vx > 0.0f) c.vx = 0.0f; c.autoTargetX = std::min(c.autoTargetX, maxRoofX - 4.0f); } } break; }
                for (auto &tr : tramps) if (std::abs((c.x + total * 0.5f) - tr.x) < 42.0f && std::abs((c.y + total) - tr.y) < 14.0f && c.vy >= 0.0f) { c.vy = -14.8f; c.onGround = false; c.loveTimer = 30; tr.squash = 5; }
                if (c.x <= 0.0f) { c.x = 0.0f; if (c.vx < 0.0f) c.vx = 0.0f; c.autoTargetX = std::max(c.autoTargetX, 0.0f); }
                if (c.y > static_cast<float>(sh - total)) { c.y = static_cast<float>(sh - total); c.vy = 0.0f; c.onGround = true; }
                if (cfg.effectMode == 3 && !drifts.empty() && c.onGround && c.y + total >= static_cast<float>(sh - 44) && (std::abs(c.vx) > 0.05f || std::abs(c.vy) > 0.05f)) { float cx = c.x + total * 0.5f, rad = std::max(12.0f, total * 0.48f); int b0 = std::clamp(static_cast<int>((cx - rad) / 8.0f), 0, static_cast<int>(drifts.size()) - 1); int b1 = std::clamp(static_cast<int>((cx + rad) / 8.0f), 0, static_cast<int>(drifts.size()) - 1); for (int bi = b0; bi <= b1; ++bi) { float bx = bi * 8.0f + 4.0f, nd = (bx - cx) / rad; float w = std::max(0.0f, 1.0f - nd * nd); int cap = static_cast<int>(std::lround(8.0f * (1.0f - w))); if (drifts[static_cast<size_t>(bi)] > cap) drifts[static_cast<size_t>(bi)] = std::max(cap, drifts[static_cast<size_t>(bi)] - 1); } }
                if (c.x >= static_cast<float>(sw - total)) { c.x = static_cast<float>(sw - total); if (c.vx > 0.0f) c.vx = 0.0f; c.autoTargetX = std::min(c.autoTargetX, static_cast<float>(sw - total)); }
            }
            PoseKind pose = PoseKind::Idle;
            if (c.sleeping) pose = PoseKind::Sleep;
            else if (!c.onGround) pose = (c.vy < 0.0f) ? PoseKind::Jump : PoseKind::Fall;
            else if (std::abs(c.vx) > 0.1f) pose = PoseKind::Walk;
            else if (--c.blinkTimer <= 0) { pose = PoseKind::Blink; if (c.blinkTimer < -8) c.blinkTimer = 140; }
            drawCatX11(d, wins[i], gc, masks[i], maskGc, total, cfg.skinIndex, pose, !c.facingRight, c.pal, static_cast<int>(i * 97), static_cast<int>(i) == controlledIdx, c.loveTimer > 0, cfg.catAlpha);
            XMoveWindow(d, wins[i], static_cast<int>(c.x), static_cast<int>(c.y));
        }
        if (cfg.enableCatCollisions) for (size_t i = 0; i < cats.size(); ++i) for (size_t j = i + 1; j < cats.size(); ++j) { float minD = static_cast<float>(total) * 0.72f; float dx = (cats[j].x + total * 0.5f) - (cats[i].x + total * 0.5f); float dy = (cats[j].y + total * 0.5f) - (cats[i].y + total * 0.5f); if (std::abs(dx) < minD && std::abs(dy) < minD) { float overlap = (minD - std::abs(dx)) * 0.5f; float sgn = (dx >= 0.0f) ? 1.0f : -1.0f; float maxX = static_cast<float>(std::max(0, sw - total)); if (!cats[i].sleeping) cats[i].x = std::clamp(cats[i].x - sgn * overlap, 0.0f, maxX); if (!cats[j].sleeping) cats[j].x = std::clamp(cats[j].x + sgn * overlap, 0.0f, maxX); } }
        drawFxLayerX11(d, fxWin, gc, fxMask, maskGc, sw, sh, cfg.effectMode, cfg.trampolineScale, cfg.dayNightEnabled != 0, cfg.showCelestials != 0, dayPhase, particles, drifts, yarns, tramps);
        if (menuOpen && (frame % 6 == 1)) { LinuxGuiState gst{cfg.catCount, cfg.scale, cfg.catAlpha, cfg.skinIndex, cfg.effectMode, cfg.allowSurfaceClimb, cfg.enableCatCollisions, cfg.dayNightEnabled, cfg.trampolineMode, cfg.yarnMode, cfg.followMouse, cfg.laserMode, cfg.stealCursorMode}; drawLinuxSettingsWindow(d, menuWin, gc, gst, static_cast<double>(GetTickCount64()) * 0.001); }
        XFlush(d); std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    for (size_t i = 0; i < wins.size(); ++i) { XFreePixmap(d, masks[i]); XDestroyWindow(d, wins[i]); }
    XFreePixmap(d, fxMask); XDestroyWindow(d, fxWin); XDestroyWindow(d, menuWin); XFreeGC(d, maskGc); XFreeGC(d, gc); XCloseDisplay(d); return 0;
}
#endif
