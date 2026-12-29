#pragma once

#include <raylib.h>

#include <array>

struct GalaxySettings
{
    // Window settings
    int screenWidth = 1280;
    int screenHeight = 720;
    int targetFPS = 60;

    // Camera settings
    float cameraDistance = 28.0f;
    float cameraFov = 45.0f;

    // Galaxy settings
    float sunRadius = 2.0f;
    float planetScale = 1.0f;
    float satelliteScale = 1.0f;
    float orbitSpacing = 2.5f;
    int orbitCount = 5;
    Color orbitColor = {100, 150, 220, 65};
    float rotationSpeed = 1.0f;

    // Background settings
    Color backgroundColor = {8, 10, 25, 255};
    int starCount = 2000;

    std::array<Color, 6> planetColors = {{
        {80, 170, 255, 255},
        {170, 110, 255, 255},
        {80, 230, 180, 255},
        {255, 150, 80, 255},
        {255, 100, 120, 255},
        {80, 220, 255, 255}
    }};
};