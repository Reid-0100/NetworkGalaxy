#pragma once

#include <raylib.h>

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
    float orbitSpacing = 1.0f;
    float rotationSpeed = 1.0f;

    // Background settings
    Color backgroundColor = {8, 10, 25, 255};
    int starCount = 2000;
};