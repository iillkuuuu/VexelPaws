#pragma once
#include "GhostOverlay.h"
#include <vector>
#include <string>
#include <random>
#include <cmath>
#include <algorithm>

enum class EffectMode
{
    None = 0,
    Snow = 1,
    Party = 2,
    Snowdrifts = 3,
    Sakura = 4,
    Fireflies = 5
};

struct ScreenParticle
{
    float x = 0.0f;
    float y = 0.0f;
    float velX = 0.0f;
    float velY = 0.0f;
    int size = 4;
    int landedTimer = 0; // Сколько кадров лежит на окне
    uint8_t r = 255, g = 255, b = 255;
    float phase = 0.0f;
};

class ScreenEffects
{
private:
    std::vector<ScreenParticle> particles;
    EffectMode currentMode = EffectMode::None;
    std::vector<float> snowHeightMap;
    int mapWidth = 0;

public:
    int snowSizeMult = 1; // 1..6 (множитель размера снежинок)
    bool dayNightEnabled = false;
    float dayNightSpeed = 1.0f;
    bool showCelestials = true;
    float dayPhase = 0.0f;

    void drawDayNightLayer(GhostOverlay &screen, int primaryLeft, int primaryTop, int primaryW, int primaryH)
    {
        if (!dayNightEnabled)
            return;

        dayPhase = std::fmod(dayPhase + 0.0004f * dayNightSpeed, 6.283185f);
        if (dayPhase < 0.0f)
            dayPhase += 6.283185f;

        float s = std::sin(dayPhase);
        float nightFactor = std::max(0.0f, s);
        uint8_t darkness = (uint8_t)(nightFactor * 135.0f);
        if (darkness > 0)
        {
            screen.drawRect(screen.getLeft(), screen.getTop(), screen.getWidth(), screen.getHeight(), 10, 15, 45, true, darkness);
        }

        if (showCelestials)
        {
            bool isNight = (s >= 0.0f);
            float localPhase = isNight ? dayPhase : (dayPhase - 3.141592f);
            float progress = std::max(0.0f, std::min(1.0f, localPhase / 3.141592f));

            int cx = primaryLeft - 40 + (int)(progress * (primaryW + 80));
            float arc = std::sin(progress * 3.141592f);
            int baseH = std::max(120, primaryH / 6);
            int cy = primaryTop + baseH - (int)(arc * (baseH * 0.7f));

            if (!isNight)
            {
                screen.drawCircle(cx, cy, 26, 255, 220, 60, true, 65);
                screen.drawCircle(cx, cy, 18, 255, 235, 90, true, 245);
            }
            else
            {
                screen.drawCircle(cx, cy, 22, 180, 200, 255, true, 50);
                screen.drawCircle(cx, cy, 15, 225, 230, 245, true, 240);
                screen.drawCircle(cx - 4, cy - 3, 3, 185, 190, 210, true, 200);
                screen.drawCircle(cx + 5, cy + 4, 2, 185, 190, 210, true, 200);
            }
        }
    }

private:
    void spawnSnowflake(int screenW, bool atTop, std::mt19937 &rng, int sizeMult = 1)
    {
        ScreenParticle p;
        p.x = (float)(rng() % std::max(1, screenW));
        p.y = atTop ? -(float)(rng() % 40) : (float)(rng() % std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN)));
        p.size = ((rng() % 3 == 0) ? 6 : 4) * sizeMult;
        p.velY = (1.2f + (rng() % 20) * 0.1f) * (sizeMult > 1 ? 1.35f : 1.0f);
        p.velX = 0.0f;
        p.r = 235;
        p.g = 245;
        p.b = 255;
        p.phase = (rng() % 628) * 0.01f;
        particles.push_back(p);
    }

    void spawnConfetti(int screenW, bool atTop, std::mt19937 &rng)
    {
        static const uint8_t palette[6][3] = {
            {255, 70, 95}, {255, 215, 45}, {75, 225, 255}, {175, 85, 255}, {95, 245, 130}, {255, 140, 50}};
        ScreenParticle p;
        p.x = (float)(rng() % std::max(1, screenW));
        p.y = atTop ? -(float)(rng() % 40) : (float)(rng() % std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN)));
        p.size = (rng() % 2 == 0) ? 6 : 5;
        p.velY = 2.0f + (rng() % 25) * 0.1f;
        p.velX = ((int)(rng() % 21) - 10) * 0.15f;
        int cIdx = rng() % 6;
        p.r = palette[cIdx][0];
        p.g = palette[cIdx][1];
        p.b = palette[cIdx][2];
        p.phase = (rng() % 628) * 0.01f;
        particles.push_back(p);
    }

    void spawnSakura(int screenW, bool atTop, std::mt19937 &rng)
    {
        static const uint8_t palette[4][3] = {{255, 183, 197}, {255, 209, 220}, {244, 154, 194}, {255, 228, 235}};
        ScreenParticle p;
        p.x = (float)(rng() % std::max(1, screenW));
        p.y = atTop ? -(float)(rng() % 40) : (float)(rng() % std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN)));
        p.size = (rng() % 2 == 0) ? 6 : 5;
        p.velY = 1.0f + (rng() % 14) * 0.08f;
        p.velX = 0.35f + (rng() % 10) * 0.05f;
        int cIdx = rng() % 4;
        p.r = palette[cIdx][0];
        p.g = palette[cIdx][1];
        p.b = palette[cIdx][2];
        p.phase = (rng() % 628) * 0.01f;
        particles.push_back(p);
    }

    void spawnFirefly(int screenW, std::mt19937 &rng)
    {
        static const uint8_t palette[3][3] = {{255, 240, 110}, {195, 255, 115}, {255, 205, 85}};
        ScreenParticle p;
        p.x = (float)(rng() % std::max(1, screenW));
        p.y = (float)(rng() % std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN)));
        p.size = 4;
        p.velX = ((int)(rng() % 11) - 5) * 0.14f;
        p.velY = ((int)(rng() % 11) - 5) * 0.12f;
        int cIdx = rng() % 3;
        p.r = palette[cIdx][0];
        p.g = palette[cIdx][1];
        p.b = palette[cIdx][2];
        p.phase = (rng() % 628) * 0.01f;
        particles.push_back(p);
    }

public:
    EffectMode getMode() const { return currentMode; }

    std::string getModeName() const
    {
        if (currentMode == EffectMode::Snow)
            return "Snow";
        if (currentMode == EffectMode::Party)
            return "Party";
        if (currentMode == EffectMode::Snowdrifts)
            return "Snowdrifts";
        if (currentMode == EffectMode::Sakura)
            return "Sakura";
        if (currentMode == EffectMode::Fireflies)
            return "Fireflies";
        return "OFF";
    }

    void setMode(EffectMode mode, int screenW, std::mt19937 &rng)
    {
        currentMode = mode;
        particles.clear();
        int mult = std::max(1, std::min(6, snowSizeMult));
        if (mode == EffectMode::Snow)
        {
            for (int i = 0; i < 140; ++i)
                spawnSnowflake(screenW, false, rng, mult);
        }
        else if (mode == EffectMode::Fireflies)
        {
            for (int i = 0; i < 55; ++i)
                spawnFirefly(screenW, rng);
        }
        else if (mode == EffectMode::Sakura)
        {
            for (int i = 0; i < 95; ++i)
                spawnSakura(screenW, false, rng);
        }
        else if (mode == EffectMode::Snowdrifts)
        {
            snowHeightMap.clear();
            mapWidth = 0;
            for (int i = 0; i < 65; ++i)
                spawnSnowflake(screenW, false, rng, mult);
        }
        else if (mode == EffectMode::Party)
        {
            for (int i = 0; i < 110; ++i)
                spawnConfetti(screenW, false, rng);
        }
    }

    template <typename BoxVec, typename CatVec, typename OccFn>
    void updateAndDraw(GhostOverlay &screen, const BoxVec &boxes, CatVec &cats, int catSize, float jumpPower, int animTimer, float mouseVelX, std::mt19937 &rng, OccFn isVisibleFn)
    {
        if (currentMode == EffectMode::None)
            return;

        int screenL = screen.getLeft();
        int screenT = screen.getTop();
        int screenW = screen.getWidth();
        int screenH = screen.getHeight();
        float wind = std::max(-2.5f, std::min(2.5f, mouseVelX * 0.08f));

        if (currentMode == EffectMode::Snowdrifts)
        {
            int cols = std::max(1, screenW / 4);
            if ((int)snowHeightMap.size() != cols)
            {
                snowHeightMap.assign(cols, 0.0f);
                mapWidth = screenW;
            }
            for (float &h : snowHeightMap)
            {
                if (h > 0.0f)
                    h = std::max(0.0f, h - 0.002f);
            }
        }

        // 1. Взаимодействие котиков с эффектом вечеринки
        if (currentMode == EffectMode::Party)
        {
            for (size_t i = 0; i < cats.size(); ++i)
            {
                auto &c = cats[i];
                if (c.isSleeping)
                    continue;
                int beat = (animTimer + c.animOffset) % 90;
                if (beat == 0 && c.onGround && std::abs(c.velX) < 0.5f)
                {
                    c.velY = jumpPower * 0.55f;
                    c.onGround = false;
                    c.facingRight = !c.facingRight;
                }
                int noteCycle = (animTimer + c.animOffset * 3) % 70;
                if (noteCycle < 55)
                {
                    int nx = (int)(c.x + catSize * 0.35f + std::sin(noteCycle * 0.15f) * 8.0f);
                    int ny = (int)(c.y - 14 - noteCycle * 0.5f);
                    uint8_t nAlpha = (uint8_t)(240 - noteCycle * 3);
                    int ps = 2;

                    screen.drawRect(nx, ny + 4 * ps, 2 * ps, 2 * ps, 255, 220, 90, true, nAlpha);
                    screen.drawRect(nx + 2 * ps, ny, ps, 5 * ps, 255, 220, 90, true, nAlpha);
                    screen.drawRect(nx + 3 * ps, ny + ps, ps, ps, 255, 220, 90, true, nAlpha);
                }
            }
        }

        // 2. Физика и отрисовка частиц (снег, крупные хлопья и конфетти)
        for (size_t i = 0; i < particles.size(); ++i)
        {
            ScreenParticle &p = particles[i];

            if (p.landedTimer > 0)
            {
                p.landedTimer--;

                if (currentMode == EffectMode::Snow)
                {
                    for (auto &c : cats)
                    {
                        if (std::abs(c.velX) > 1.0f &&
                            p.x >= c.x && p.x <= c.x + catSize &&
                            std::abs((c.y + catSize) - p.y) < 12.0f)
                        {
                            p.landedTimer = 0;
                            p.velY = -2.5f - (rng() % 20) * 0.1f;
                            p.velX = (c.velX > 0 ? -1.0f : 1.0f) * (1.5f + (rng() % 20) * 0.1f);
                            break;
                        }
                    }
                }

                if (p.landedTimer == 0 && p.velY >= 0.0f)
                {
                    p.y = (float)(screenT - 10);
                    p.x = (float)(screenL + rng() % std::max(1, screenW));
                    p.velY = (currentMode == EffectMode::Snow) ? (1.2f + (rng() % 20) * 0.1f) : (2.0f + (rng() % 25) * 0.1f);
                    p.velX = 0.0f;
                }
            }
            else
            {
                p.phase += 0.05f;
                float sway = std::sin(p.phase) * ((currentMode == EffectMode::Party || currentMode == EffectMode::Sakura) ? 1.45f : 0.7f);
                p.x += p.velX + sway + wind;
                p.y += p.velY;
                p.velX *= 0.95f; // Плавное торможение подброшенного котиком снега
                if (p.velY < 1.2f)
                    p.velY += 0.15f;

                if (p.x < screenL)
                    p.x += screenW;
                if (p.x >= screenL + screenW)
                    p.x -= screenW;

                bool hitCat = false;
                for (auto &c : cats)
                {
                    if (p.x + p.size >= c.x && p.x <= c.x + catSize && p.y + p.size >= c.y && p.y <= c.y + catSize * 0.5f)
                    {
                        if ((currentMode == EffectMode::Snow || currentMode == EffectMode::Snowdrifts || currentMode == EffectMode::Sakura || currentMode == EffectMode::Fireflies) && rng() % 25 == 0)
                        {
                            c.loveTimer = 35;
                        }
                        p.y = (float)(screenT - 20);
                        p.x = (float)(screenL + rng() % std::max(1, screenW));
                        p.velX = 0.0f;
                        hitCat = true;
                        break;
                    }
                }
                if (hitCat)
                    continue;

                if (p.velY > 0)
                {
                    for (const auto &b : boxes)
                    {
                        if (p.y + p.size >= b.top - 4 && p.y <= b.top + 6 && p.x + p.size >= b.left && p.x <= b.right)
                        {
                            if (!b.isFloor)
                            {
                                if (currentMode == EffectMode::Snowdrifts)
                                    continue; // Сугробы копятся только на полу (0 нагрузки при открытии окон)
                                static HWND lastCheckedHwnd = nullptr;
                                static int lastBucketX = -99999;
                                static bool lastVisible = false;
                                int bucketX = ((int)p.x) >> 4;
                                if (b.hwnd != lastCheckedHwnd || bucketX != lastBucketX)
                                {
                                    lastCheckedHwnd = b.hwnd;
                                    lastBucketX = bucketX;
                                    lastVisible = isVisibleFn(b.hwnd, (int)p.x, b.top + 5);
                                }
                                if (!lastVisible)
                                    continue;
                            }
                            if (currentMode == EffectMode::Snowdrifts && !snowHeightMap.empty())
                            {
                                int centerCol = ((int)(p.x + p.size * 0.5f) - screenL) / 4;
                                for (int dc = -2; dc <= 2; ++dc)
                                {
                                    int col = std::max(0, std::min((int)snowHeightMap.size() - 1, centerCol + dc));
                                    snowHeightMap[col] = std::min(16.0f, snowHeightMap[col] + (dc == 0 ? 2.5f : 1.5f));
                                }
                                p.y = (float)(screenT - 20);
                                p.x = (float)(screenL + rng() % std::max(1, screenW));
                                p.velX = 0.0f;
                            }
                            else
                            {
                                p.y = (float)(b.top - p.size / 2);
                                p.landedTimer = (currentMode == EffectMode::Snow) ? (150 + rng() % 180) : (60 + rng() % 90);
                            }
                            break;
                        }
                    }
                }
                if (p.y > screenT + screenH)
                {
                    p.velX = 0.0f;
                    p.y = -20.0f;
                    p.x = (float)(rng() % std::max(1, screenW));
                }
            }
            uint8_t alpha = (currentMode == EffectMode::Snow || currentMode == EffectMode::Snowdrifts) ? 225 : 230;
            screen.drawRect((int)p.x, (int)p.y, p.size, p.size, p.r, p.g, p.b, true, alpha);
        }
        // 3. Отрисовка сугробов (вынесено из цикла частиц — 1 раз за кадр!)
        if (currentMode == EffectMode::Snowdrifts && !snowHeightMap.empty())
        {
            int floorTop = 999999;
            for (const auto &b : boxes)
            {
                if (b.isFloor && b.top < floorTop)
                    floorTop = b.top;
            }
            if (floorTop < 999999)
            {
                for (const auto &cat : cats)
                {
                    if (std::abs(cat.velX) > 1.0f && cat.onGround && std::abs((cat.y + catSize) - floorTop) < 16.0f)
                    {
                        int cStart = std::max(0, ((int)cat.x - screenL) / 4);
                        int cEnd = std::min((int)snowHeightMap.size() - 1, ((int)(cat.x + catSize) - screenL) / 4);
                        for (int c = cStart; c <= cEnd; ++c)
                        {
                            if (snowHeightMap[c] > 2.0f)
                            {
                                snowHeightMap[c] = std::max(0.0f, snowHeightMap[c] - 3.5f);
                                if (rng() % 3 == 0 && !particles.empty())
                                {
                                    ScreenParticle &sp = particles[rng() % particles.size()];
                                    sp.x = (float)(screenL + c * 4);
                                    sp.y = (float)(cat.y + catSize - 4);
                                    sp.velY = -2.5f - (rng() % 20) * 0.1f;
                                    sp.velX = (cat.velX > 0 ? -1.0f : 1.0f) * (1.5f + (rng() % 20) * 0.1f);
                                    sp.landedTimer = 0;
                                }
                            }
                        }
                    }
                }
                int cols = (int)snowHeightMap.size();
                for (int c = 0; c < cols; ++c)
                {
                    int h = (int)snowHeightMap[c];
                    if (h > 0)
                    {
                        int px = screenL + c * 4;
                        screen.drawRect(px, floorTop - h, 4, h, 235, 245, 255, true, 255);
                        screen.drawRect(px, floorTop - h, 4, 2, 255, 255, 255, true, 255);
                    }
                }
            }
        }
    }
};