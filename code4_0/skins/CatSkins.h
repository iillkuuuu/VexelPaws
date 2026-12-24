#pragma once
#include "../core/GhostOverlay.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

using Sprite = std::vector<std::string>;
struct ColorRGB { uint8_t r, g, b; };
struct CatPalette { std::string name; ColorRGB body, accent, eyes; };
struct CatSkinSet { std::string skinName; const Sprite *Idle; const Sprite *Walk; const Sprite *Blink; const Sprite *Jump; const Sprite *Fall; const Sprite *Climb1; const Sprite *Climb2; const Sprite *Grabbed; const Sprite *Sleep; };
enum class SkinStyle { Classic = 0, Royal, Cyber, Ninja, Realistic, Astro, Wizard, Pirate, Winter, Party };
enum class PoseKind { Idle = 0, Walk, Blink, Jump, Fall, Climb1, Climb2, Grabbed, Sleep };

namespace CatSprites {
    inline const Sprite ClassicIdle = {"classic:idle"}, ClassicWalk = {"classic:walk"}, ClassicBlink = {"classic:blink"}, ClassicJump = {"classic:jump"}, ClassicFall = {"classic:fall"}, ClassicClimb1 = {"classic:climb1"}, ClassicClimb2 = {"classic:climb2"}, ClassicGrabbed = {"classic:grabbed"}, ClassicSleep = {"classic:sleep"};
    inline const Sprite RoyalIdle = {"royal:idle"}, RoyalWalk = {"royal:walk"}, RoyalBlink = {"royal:blink"}, RoyalJump = {"royal:jump"}, RoyalFall = {"royal:fall"}, RoyalClimb1 = {"royal:climb1"}, RoyalClimb2 = {"royal:climb2"}, RoyalGrabbed = {"royal:grabbed"}, RoyalSleep = {"royal:sleep"};
    inline const Sprite CyberIdle = {"cyber:idle"}, CyberWalk = {"cyber:walk"}, CyberBlink = {"cyber:blink"}, CyberJump = {"cyber:jump"}, CyberFall = {"cyber:fall"}, CyberClimb1 = {"cyber:climb1"}, CyberClimb2 = {"cyber:climb2"}, CyberGrabbed = {"cyber:grabbed"}, CyberSleep = {"cyber:sleep"};
    inline const Sprite NinjaIdle = {"ninja:idle"}, NinjaWalk = {"ninja:walk"}, NinjaBlink = {"ninja:blink"}, NinjaJump = {"ninja:jump"}, NinjaFall = {"ninja:fall"}, NinjaClimb1 = {"ninja:climb1"}, NinjaClimb2 = {"ninja:climb2"}, NinjaGrabbed = {"ninja:grabbed"}, NinjaSleep = {"ninja:sleep"};
    inline const Sprite RealIdle = {"real:idle"}, RealWalk = {"real:walk"}, RealBlink = {"real:blink"}, RealJump = {"real:jump"}, RealFall = {"real:fall"}, RealClimb1 = {"real:climb1"}, RealClimb2 = {"real:climb2"}, RealGrabbed = {"real:grabbed"}, RealSleep = {"real:sleep"};
    inline const Sprite AstroIdle = {"astro:idle"}, AstroWalk = {"astro:walk"}, AstroBlink = {"astro:blink"}, AstroJump = {"astro:jump"}, AstroFall = {"astro:fall"}, AstroClimb1 = {"astro:climb1"}, AstroClimb2 = {"astro:climb2"}, AstroGrabbed = {"astro:grabbed"}, AstroSleep = {"astro:sleep"};
    inline const Sprite WizardIdle = {"wizard:idle"}, WizardWalk = {"wizard:walk"}, WizardBlink = {"wizard:blink"}, WizardJump = {"wizard:jump"}, WizardFall = {"wizard:fall"}, WizardClimb1 = {"wizard:climb1"}, WizardClimb2 = {"wizard:climb2"}, WizardGrabbed = {"wizard:grabbed"}, WizardSleep = {"wizard:sleep"};
    inline const Sprite PirateIdle = {"pirate:idle"}, PirateWalk = {"pirate:walk"}, PirateBlink = {"pirate:blink"}, PirateJump = {"pirate:jump"}, PirateFall = {"pirate:fall"}, PirateClimb1 = {"pirate:climb1"}, PirateClimb2 = {"pirate:climb2"}, PirateGrabbed = {"pirate:grabbed"}, PirateSleep = {"pirate:sleep"};
    inline const Sprite WinterIdle = {"winter:idle"}, WinterWalk = {"winter:walk"}, WinterBlink = {"winter:blink"}, WinterJump = {"winter:jump"}, WinterFall = {"winter:fall"}, WinterClimb1 = {"winter:climb1"}, WinterClimb2 = {"winter:climb2"}, WinterGrabbed = {"winter:grabbed"}, WinterSleep = {"winter:sleep"};
    inline const Sprite PartyIdle = {"party:idle"}, PartyWalk = {"party:walk"}, PartyBlink = {"party:blink"}, PartyJump = {"party:jump"}, PartyFall = {"party:fall"}, PartyClimb1 = {"party:climb1"}, PartyClimb2 = {"party:climb2"}, PartyGrabbed = {"party:grabbed"}, PartySleep = {"party:sleep"};
    inline const Sprite YarnBall = {"item:yarn"};
    inline const Sprite Trampoline = {"item:trampoline"};
    inline const Sprite Heart = {"item:heart"};
}

inline const std::vector<CatSkinSet> &getAllSkinSets() {
    static const std::vector<CatSkinSet> sets = {
        {"Classic", &CatSprites::ClassicIdle, &CatSprites::ClassicWalk, &CatSprites::ClassicBlink, &CatSprites::ClassicJump, &CatSprites::ClassicFall, &CatSprites::ClassicClimb1, &CatSprites::ClassicClimb2, &CatSprites::ClassicGrabbed, &CatSprites::ClassicSleep},
        {"Royal", &CatSprites::RoyalIdle, &CatSprites::RoyalWalk, &CatSprites::RoyalBlink, &CatSprites::RoyalJump, &CatSprites::RoyalFall, &CatSprites::RoyalClimb1, &CatSprites::RoyalClimb2, &CatSprites::RoyalGrabbed, &CatSprites::RoyalSleep},
        {"Cyber", &CatSprites::CyberIdle, &CatSprites::CyberWalk, &CatSprites::CyberBlink, &CatSprites::CyberJump, &CatSprites::CyberFall, &CatSprites::CyberClimb1, &CatSprites::CyberClimb2, &CatSprites::CyberGrabbed, &CatSprites::CyberSleep},
        {"Ninja", &CatSprites::NinjaIdle, &CatSprites::NinjaWalk, &CatSprites::NinjaBlink, &CatSprites::NinjaJump, &CatSprites::NinjaFall, &CatSprites::NinjaClimb1, &CatSprites::NinjaClimb2, &CatSprites::NinjaGrabbed, &CatSprites::NinjaSleep},
        {"Realistic", &CatSprites::RealIdle, &CatSprites::RealWalk, &CatSprites::RealBlink, &CatSprites::RealJump, &CatSprites::RealFall, &CatSprites::RealClimb1, &CatSprites::RealClimb2, &CatSprites::RealGrabbed, &CatSprites::RealSleep},
        {"Astro", &CatSprites::AstroIdle, &CatSprites::AstroWalk, &CatSprites::AstroBlink, &CatSprites::AstroJump, &CatSprites::AstroFall, &CatSprites::AstroClimb1, &CatSprites::AstroClimb2, &CatSprites::AstroGrabbed, &CatSprites::AstroSleep},
        {"Wizard", &CatSprites::WizardIdle, &CatSprites::WizardWalk, &CatSprites::WizardBlink, &CatSprites::WizardJump, &CatSprites::WizardFall, &CatSprites::WizardClimb1, &CatSprites::WizardClimb2, &CatSprites::WizardGrabbed, &CatSprites::WizardSleep},
        {"Pirate", &CatSprites::PirateIdle, &CatSprites::PirateWalk, &CatSprites::PirateBlink, &CatSprites::PirateJump, &CatSprites::PirateFall, &CatSprites::PirateClimb1, &CatSprites::PirateClimb2, &CatSprites::PirateGrabbed, &CatSprites::PirateSleep},
        {"Winter", &CatSprites::WinterIdle, &CatSprites::WinterWalk, &CatSprites::WinterBlink, &CatSprites::WinterJump, &CatSprites::WinterFall, &CatSprites::WinterClimb1, &CatSprites::WinterClimb2, &CatSprites::WinterGrabbed, &CatSprites::WinterSleep},
        {"Party", &CatSprites::PartyIdle, &CatSprites::PartyWalk, &CatSprites::PartyBlink, &CatSprites::PartyJump, &CatSprites::PartyFall, &CatSprites::PartyClimb1, &CatSprites::PartyClimb2, &CatSprites::PartyGrabbed, &CatSprites::PartySleep}
    };
    return sets;
}
inline int getSkinCount() { return static_cast<int>(getAllSkinSets().size()); }
inline const CatSkinSet &getSkinSet(int idx) { const auto &s = getAllSkinSets(); return s.at(static_cast<std::size_t>(std::max(0, std::min(static_cast<int>(s.size()) - 1, idx)))); }
inline CatPalette getRandomNaturalPalette(std::mt19937 &rng) {
    static const std::vector<CatPalette> pals = {
        {"Ginger", {238, 148, 66}, {255, 240, 215}, {72, 185, 92}},
        {"Tuxedo", {44, 46, 56}, {245, 246, 250}, {242, 204, 72}},
        {"Snow", {242, 244, 248}, {214, 222, 236}, {88, 174, 245}},
        {"Smoky", {118, 124, 138}, {226, 230, 238}, {245, 198, 68}},
        {"Cream", {242, 218, 178}, {255, 248, 236}, {92, 178, 225}},
        {"Cocoa", {128, 86, 58}, {238, 222, 198}, {112, 212, 108}}
    };
    return pals.at(static_cast<std::size_t>(rng() % pals.size()));
}
namespace VectorCatDetail {
    inline void ensureGdiPlus() { static ULONG_PTR token = 0; if (!token) { Gdiplus::GdiplusStartupInput input; Gdiplus::GdiplusStartup(&token, &input, nullptr); } }
    inline Gdiplus::Color col(uint8_t a, int r, int g, int b) { return Gdiplus::Color(a, static_cast<BYTE>(std::clamp(r, 0, 255)), static_cast<BYTE>(std::clamp(g, 0, 255)), static_cast<BYTE>(std::clamp(b, 0, 255))); }
    inline void addRoundRect(Gdiplus::GraphicsPath &path, float x, float y, float w, float h, float r) { float d = std::min({r * 2.0f, w, h}); if (d <= 0.1f) { path.AddRectangle(Gdiplus::RectF(x, y, w, h)); return; } path.AddArc(x, y, d, d, 180.0f, 90.0f); path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f); path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f); path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f); path.CloseFigure(); }
    inline void fillRoundRect(Gdiplus::Graphics &g, float x, float y, float w, float h, float r, const Gdiplus::Brush &br, const Gdiplus::Pen *pen = nullptr) { Gdiplus::GraphicsPath p; addRoundRect(p, x, y, w, h, r); g.FillPath(&br, &p); if (pen) g.DrawPath(pen, &p); }
    inline void decodeTag(const Sprite &sp, SkinStyle &style, PoseKind &pose) { style = SkinStyle::Classic; pose = PoseKind::Idle; if (sp.empty()) return; const std::string &tag = sp.at(0); if (tag.rfind("royal:", 0) == 0) style = SkinStyle::Royal; else if (tag.rfind("cyber:", 0) == 0) style = SkinStyle::Cyber; else if (tag.rfind("ninja:", 0) == 0) style = SkinStyle::Ninja; else if (tag.rfind("real:", 0) == 0) style = SkinStyle::Realistic; else if (tag.rfind("astro:", 0) == 0) style = SkinStyle::Astro; else if (tag.rfind("wizard:", 0) == 0) style = SkinStyle::Wizard; else if (tag.rfind("pirate:", 0) == 0) style = SkinStyle::Pirate; else if (tag.rfind("winter:", 0) == 0) style = SkinStyle::Winter; else if (tag.rfind("party:", 0) == 0) style = SkinStyle::Party; if (tag.find(":walk") != std::string::npos) pose = PoseKind::Walk; else if (tag.find(":blink") != std::string::npos) pose = PoseKind::Blink; else if (tag.find(":jump") != std::string::npos) pose = PoseKind::Jump; else if (tag.find(":fall") != std::string::npos) pose = PoseKind::Fall; else if (tag.find(":climb1") != std::string::npos) pose = PoseKind::Climb1; else if (tag.find(":climb2") != std::string::npos) pose = PoseKind::Climb2; else if (tag.find(":grabbed") != std::string::npos) pose = PoseKind::Grabbed; else if (tag.find(":sleep") != std::string::npos) pose = PoseKind::Sleep; }
    inline void blitArgbToOverlay(GhostOverlay &screen, int dstX, int dstY, Gdiplus::Bitmap &bmp, uint8_t globalAlpha) { const int w = static_cast<int>(bmp.GetWidth()), h = static_cast<int>(bmp.GetHeight()); Gdiplus::BitmapData data{}; Gdiplus::Rect rect(0, 0, w, h); if (bmp.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) return; const uint8_t *base = static_cast<const uint8_t *>(data.Scan0); for (int row = 0; row < h; ++row) { const uint8_t *px = base + row * data.Stride; for (int col = 0; col < w; ++col) { uint8_t b = px[col * 4], g = px[col * 4 + 1], r = px[col * 4 + 2], a = static_cast<uint8_t>((static_cast<int>(px[col * 4 + 3]) * globalAlpha) / 255); if (a < 8) continue; int runEnd = col + 1; while (runEnd < w && px[runEnd * 4 + 2] == r && px[runEnd * 4 + 1] == g && px[runEnd * 4] == b && static_cast<uint8_t>((static_cast<int>(px[runEnd * 4 + 3]) * globalAlpha) / 255) == a) ++runEnd; screen.drawRect(dstX + col, dstY + row, runEnd - col, 1, r, g, b, true, a); col = runEnd - 1; } } bmp.UnlockBits(&data); }
}
inline void drawCatSprite(GhostOverlay &screen, int x, int y, int scale, bool flipX, const Sprite &sprite, const CatPalette &pal, uint8_t alpha = 255) {
    if (scale <= 0 || sprite.empty()) return;
    const std::string &tag = sprite.at(0);
    auto rect = [&](int rx, int ry, int rw, int rh, int r, int g, int b, uint8_t a = 255) {
        if (rw <= 0 || rh <= 0) return;
        uint8_t cr = static_cast<uint8_t>(std::clamp(r, 0, 255));
        uint8_t cg = static_cast<uint8_t>(std::clamp(g, 0, 255));
        uint8_t cb = static_cast<uint8_t>(std::clamp(b, 0, 255));
        uint8_t ca = static_cast<uint8_t>((static_cast<int>(a) * alpha) / 255);
        screen.drawRect(rx, ry, rw, rh, cr, cg, cb, true, ca);
    };
    if (tag.rfind("item:", 0) == 0) {
        int sz = std::max(16, scale * 8);
        int u = std::max(1, sz / 16);
        if (tag == "item:yarn") {
            rect(x + 2 * u, y + 2 * u, 12 * u, 12 * u, 224, 48, 72);
            rect(x + 3 * u, y + 3 * u, 10 * u, 2 * u, 246, 94, 118);
            rect(x + 2 * u, y + 7 * u, 12 * u, 2 * u, 168, 24, 46);
            rect(x + 7 * u, y + 2 * u, 2 * u, 12 * u, 168, 24, 46);
        } else if (tag == "item:trampoline") {
            rect(x + 2 * u, y + 11 * u, 2 * u, 5 * u, 148, 156, 170);
            rect(x + 12 * u, y + 11 * u, 2 * u, 5 * u, 148, 156, 170);
            rect(x + u, y + 8 * u, 14 * u, 3 * u, pal.body.r, pal.body.g, pal.body.b);
            rect(x + 2 * u, y + 8 * u, 12 * u, u, pal.accent.r, pal.accent.g, pal.accent.b);
        } else if (tag == "item:heart") {
            rect(x + 2 * u, y + 3 * u, 5 * u, 5 * u, 244, 64, 102);
            rect(x + 9 * u, y + 3 * u, 5 * u, 5 * u, 244, 64, 102);
            rect(x + 2 * u, y + 6 * u, 12 * u, 4 * u, 244, 64, 102);
            rect(x + 4 * u, y + 10 * u, 8 * u, 3 * u, 244, 64, 102);
            rect(x + 6 * u, y + 13 * u, 4 * u, 2 * u, 244, 64, 102);
        }
        return;
    }
    SkinStyle style = SkinStyle::Classic;
    PoseKind pose = PoseKind::Idle;
    VectorCatDetail::decodeTag(sprite, style, pose);
    int total = std::max(32, scale * 16);
    double now = static_cast<double>(GetTickCount64()) * 0.001;
    double phase = now * 4.8 + static_cast<double>((x * 13 + y * 7) & 511) * 0.012;
    bool isMoving = (pose == PoseKind::Walk || pose == PoseKind::Jump || pose == PoseKind::Fall); double breathY = isMoving ? (1.0 + 0.032 * std::sin(phase)) : 1.0;
    double bottomY = static_cast<double>(y + total);
    int stepPx = (pose == PoseKind::Walk) ? static_cast<int>(std::lround(std::sin(now * 12.0) * 1.3)) : 0;
    int tailDy = isMoving ? static_cast<int>(std::lround(std::sin(phase * 1.4) * 1.1)) : 0;
    auto part = [&](int lx, int ly, int lw, int lh, int r, int g, int b, uint8_t a = 255) {
        int px = flipX ? (32 - lx - lw) : lx;
        int x0 = x + (px * total) / 32;
        int x1 = x + ((px + lw) * total) / 32;
        double f0 = (32.0 - static_cast<double>(ly)) * (static_cast<double>(total) / 32.0) * breathY;
        double f1 = (32.0 - static_cast<double>(ly + lh)) * (static_cast<double>(total) / 32.0) * breathY;
        int y0 = static_cast<int>(std::lround(bottomY - f0));
        int y1 = static_cast<int>(std::lround(bottomY - f1));
        rect(x0, y0, std::max(1, x1 - x0), std::max(1, y1 - y0), r, g, b, a);
    };
    int br = pal.body.r, bg = pal.body.g, bb = pal.body.b;
    int sr = br - 24, sg = bg - 24, sb = bb - 24;
    int mr = br - 48, mg = bg - 48, mb = bb - 48;
    int ar = pal.accent.r, ag = pal.accent.g, ab = pal.accent.b;
    int hy = (pose == PoseKind::Sleep) ? 5 : (pose == PoseKind::Jump ? -2 : 0);
    int bodyY = 10 + hy;
    int bodyH = (pose == PoseKind::Sleep) ? 19 : 16;
    // Ступенчатый хвостик сбоку (как на примере, без внешней чёрной рамки)
    part(25, 21 + hy, 4, 2, br, bg, bb);
    part(28, 19 + hy + tailDy, 3, 2, br, bg, bb);
    part(2, 20 + hy, 2, 2, br, bg, bb);
    // Аккуратные треугольные ушки без рамки (скрываются под низкой шапкой)
    if (style != SkinStyle::Winter && style != SkinStyle::Wizard) {
        part(4, bodyY - 4, 5, 4, br, bg, bb);
        part(5, bodyY - 3, 3, 3, 240, 152, 178);
        part(19, bodyY - 4, 5, 4, br, bg, bb);
        part(20, bodyY - 3, 3, 3, 240, 152, 178);
    }
    // Широкий плоский квадратный корпус с лёгкой тенью в нижней части
    part(4, bodyY, 20, bodyH, br, bg, bb);
    part(4, bodyY + bodyH - 3, 20, 3, sr, sg, sb);
    // Две короткие вертикальные полоски на лбу
    part(11, bodyY + 2, 1, 3, mr, mg, mb);
    part(16, bodyY + 2, 1, 3, mr, mg, mb);
    // Большие тёмные квадратные глаза и светлая полоска мордочки под ними
    int eyeY = bodyY + 6;
    if (pose == PoseKind::Blink || pose == PoseKind::Sleep) {
        part(7, eyeY + 2, 4, 1, 18, 22, 28);
        part(17, eyeY + 2, 4, 1, 18, 22, 28);
    } else {
        part(7, eyeY, 4, 4, 18, 22, 28);
        part(17, eyeY, 4, 4, 18, 22, 28);
    }
    part(10, eyeY + 4, 8, 1, ar, ag, ab);
    part(13, eyeY + 4, 2, 1, 244, 148, 174);
    // Три короткие расставленные ножки внизу
    if (pose != PoseKind::Sleep) {
        int l1 = std::max(0, stepPx);
        int l2 = std::max(0, -stepPx);
        part(5, 26 - l1, 4, 6 + l1, br, bg, bb);
        part(12, 26 - l2, 4, 6 + l2, br, bg, bb);
        part(19, 26 - l1, 4, 6 + l1, br, bg, bb);
    }
    // Аксессуары в том же чистом стиле без обводки
    int redR = 204, redG = 28, redB = 34;
    int furR = 248, furG = 248, furB = 252;
    if (style == SkinStyle::Winter) {
        part(4, bodyY - 4, 20, 3, redR, redG, redB);
        part(19, bodyY - 6, 6, 2, redR, redG, redB);
        part(24, bodyY - 6, 3, 3, furR, furG, furB);
        part(4, bodyY - 1, 20, 2, furR, furG, furB);
        part(3, bodyY + 11, 22, 3, redR, redG, redB);
        part(19, bodyY + 12, 1, 1, furR, furG, furB);
        part(18, bodyY + 14, 4, 5, redR, redG, redB);
        part(18, bodyY + 19, 4, 2, furR, furG, furB);
    } else if (style == SkinStyle::Royal) {
        part(7, bodyY - 6, 14, 2, 248, 204, 56);
        part(7, bodyY - 8, 2, 2, 248, 204, 56);
        part(13, bodyY - 9, 2, 3, 248, 204, 56);
        part(19, bodyY - 8, 2, 2, 248, 204, 56);
        part(13, bodyY - 6, 2, 1, 224, 40, 68);
    } else if (style == SkinStyle::Cyber) {
        part(6, eyeY, 16, 4, 34, 226, 248);
        part(8, eyeY + 1, 5, 1, 215, 252, 255);
    } else if (style == SkinStyle::Ninja) {
        part(4, bodyY + 2, 20, 3, redR, redG, redB);
        part(11, bodyY + 2, 6, 3, 204, 212, 224);
        part(1, bodyY + 3, 3, 2, redR, redG, redB); part(24, bodyY + 3, 3, 2, redR, redG, redB);
    } else if (style == SkinStyle::Astro) {
        part(3, bodyY - 1, 22, 1, 232, 238, 248);
        part(3, bodyY, 1, 11, 232, 238, 248);
        part(24, bodyY, 1, 11, 232, 238, 248);
        part(4, bodyY, 20, 10, 165, 224, 255, 52);
    } else if (style == SkinStyle::Wizard) {
        part(1, bodyY - 1, 26, 2, 86, 56, 182);
        part(6, bodyY - 5, 16, 4, 98, 66, 204);
        part(11, bodyY - 9, 8, 4, 98, 66, 204);
        part(6, bodyY - 2, 16, 1, 250, 212, 68);
    } else if (style == SkinStyle::Pirate) {
        part(4, bodyY - 2, 20, 3, 184, 32, 42);
        part(4, bodyY + 5, 20, 1, 18, 22, 28);
        part(7, eyeY, 5, 4, 18, 22, 28);
    } else if (style == SkinStyle::Realistic) {
        part(4, bodyY + 4, 3, 2, mr, mg, mb);
        part(4, bodyY + 8, 4, 2, mr, mg, mb);
        part(20, bodyY + 4, 4, 2, mr, mg, mb);
        part(21, bodyY + 8, 3, 2, mr, mg, mb);
        part(26, 21 + hy, 2, 2, mr, mg, mb);
        part(29, 19 + hy + tailDy, 1, 2, mr, mg, mb);
        part(10, bodyY + 12, 8, 4, ar, ag, ab);
        part(4, bodyY + 11, 20, 2, 168, 48, 52);
        part(13, bodyY + 12, 2, 2, 248, 204, 56);
    } else if (style == SkinStyle::Party) {
        part(9, bodyY - 6, 10, 2, 246, 86, 158);
        part(11, bodyY - 8, 6, 2, 72, 218, 252);
        part(13, bodyY - 10, 2, 2, 252, 220, 68);
    }
}
