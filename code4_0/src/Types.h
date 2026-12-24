#pragma once
#include <windows.h>
#include <vector>
#include "../skins/CatSkins.h"

struct WindowBox
{
    HWND hwnd;
    int left, right, top, bottom;
    bool isFloor;
};

using BoxList = std::vector<WindowBox>;

struct Cat
{
    float x = 0.0f, y = 0.0f;
    float velX = 0.0f, velY = 0.0f;
    bool onGround = false;
    bool isClimbing = false;
    bool isSurfaceClimbing = false;
    bool facingRight = true;
    int climbCooldown = 0;
    int jumpCooldown = 0;
    int ledgeVaultFrames = 0;
    int loveTimer = 0;
    int animOffset = 0;
    int chosenWallSide = 0;
    HWND targetRoofHwnd = nullptr;
    bool isSleeping = false;
    float autoTargetX = 300.0f;
    int autoDecisionTimer = 0;
    CatPalette palette;
    WindowBox currentPlatform = {nullptr, -500, 5000, 1000, 1500, true};
};

using CatList = std::vector<Cat>;

struct Yarn
{
    float x = 0.0f, y = 0.0f;
    float velX = 0.0f, velY = 0.0f;
    int size = 32;
};

using YarnList = std::vector<Yarn>;
