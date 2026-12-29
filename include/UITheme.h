#pragma once

#include <raylib.h>

struct UITheme
{
    // Typography
    float titleSize = 20.0f;
    float bodySize = 16.0f;
    float characterSpacing = 0.5f;

    // Layout
    float padding = 18.0f;
    float rowHeight = 30.0f;
    float cornerRadius = 10.0f;
    float borderWidth = 1.0f;
    float mouseOffset = 18.0f;
    float minCardWidth = 260.0f;

    // Card colors
    Color background = {25, 28, 38, 245};
    Color border = {85, 90, 110, 150};
    Color divider = {75, 80, 100, 160};

    // Text colors
    Color textPrimary = {255, 255, 255, 255};
    Color textSecondary = {175, 180, 195, 255};

    // Network state colors
    Color listening = {80, 170, 255, 255};
    Color connecting = {255, 180, 70, 255};
    Color established = {80, 220, 150, 255};
    Color closing = {255, 100, 120, 255};
    Color other = {180, 185, 200, 255};
};