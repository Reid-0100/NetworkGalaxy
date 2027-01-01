#pragma once

#include <raylib.h>

#include <array>

struct SunSettings
{
    // Stellar surface
    Color coreColor = {255, 255, 245, 255};
    Color surfaceColor = {255, 236, 175, 255};
    Color edgeColor = {255, 192, 100, 255};

    float intensity = 1.10f;
    float animationSpeed = 0.6f;

    // Stellar glow
    bool enableGlow = true;

    float glowRadius = 3.5f;
    float glowIntensity = 0.32f;

    Color glowColor = {255, 158, 76, 255};
};

struct LightingSettings
{
    float ambientStrength = 0.42f;
    float diffuseStrength = 0.82f;
    float specularStrength = 0.10f;
    float shininess = 32.0f;

    float rimStrength = 0.30f;
    float rimPower = 2.5f;

    Color lightColor = {255, 245, 230, 255};
};

struct ParticleSettings
{
    bool enabled = false;

    float speed = 8.0f;
    float radius = 0.065f;

    float lifetime = 3.0f;

    int maxParticles = 300;
    int maxParticlesPerUpdate = 30;

    Color addedColor = {80, 255, 180, 255};
    Color removedColor = {255, 110, 65, 255};
};

struct BackgroundSettings
{
    bool enabled = true;

    Color topColor = {3, 6, 14, 255};

    Color middleColor = {2, 4, 8, 255};

    Color bottomColor = {4, 21, 26, 255};

    float gradientStrength = 0.65f;

    float vignetteStrength = 0.35f;
};

struct RingSettings
{
    bool enabled = true;

    // Ring generation probability
    float gasGiantProbability = 0.65f;
    float iceGiantProbability = 0.45f;
    float iceProbability = 0.10f;
    float metallicProbability = 0.05f;

    // Ring radius relative to planet radius
    float innerRadiusRatio = 1.20f;

    float minOuterRadiusRatio = 1.60f;
    float maxOuterRadiusRatio = 2.10f;

    // Ring inclination in degrees
    float minTilt = 10.0f;
    float maxTilt = 45.0f;

    // Rendering quality
    int segments = 64;

    // Ring transparency
    float opacity = 0.55f;
};

struct BloomSettings
{
    // Enable bloom post-processing
    bool enabled = false;

    // Brightness threshold
    float threshold = 0.85f;

    // Bloom intensity
    float intensity = 0.15f;

    // Blur quality
    int blurIterations = 2;

    // Half-resolution rendering
    int downsampleFactor = 2;
};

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
    float sunRadius = 1.65f;
    float planetScale = 0.85f;
    float satelliteScale = 1.0f;
    float orbitSpacing = 2.5f;
    int orbitCount = 5;
    bool showOrbits = false;
    Color orbitColor = {100, 150, 220, 65};
    float rotationSpeed = 1.0f;

    // Background settings
    Color backgroundColor = {2, 5, 10, 255};
    int starCount = 3000;

    // Natural planet color palette
    std::array<Color, 24> planetColors = {{
        // Earth tones
        {158, 137, 118, 255},  // Rocky brown
        {205, 175, 135, 255},  // Sandstone
        {188, 105, 65, 255},   // Rust
        {128, 78, 52, 255},    // Dark copper

        // Blue tones
        {65, 115, 190, 255},   // Ocean blue
        {105, 175, 225, 255},  // Sky blue
        {75, 190, 195, 255},   // Turquoise
        {95, 105, 175, 255},   // Indigo

        // Green tones
        {75, 145, 105, 255},   // Emerald
        {135, 165, 90, 255},   // Olive
        {95, 180, 150, 255},   // Jade
        {155, 195, 175, 255},  // Mint

        // Warm tones
        {225, 175, 75, 255},   // Gold
        {230, 130, 60, 255},   // Amber
        {195, 75, 65, 255},    // Crimson
        {225, 145, 125, 255},  // Coral

        // Purple tones
        {135, 95, 175, 255},   // Amethyst
        {175, 140, 205, 255},  // Lavender
        {175, 85, 135, 255},   // Rose
        {115, 80, 125, 255},   // Plum

        // Neutral tones
        {210, 220, 230, 255},  // Ice white
        {155, 165, 180, 255},  // Silver
        {105, 120, 140, 255},  // Slate
        {225, 210, 170, 255}   // Ivory
    }};

    // Random color variations
    float planetHueVariation = 4.0f;
    float planetSaturationVariation = 0.03f;
    float planetBrightnessVariation = 0.05f;

    LightingSettings lighting{};
    SunSettings sun{};
    ParticleSettings particles{};
    BackgroundSettings background{};
    RingSettings rings{};
    BloomSettings bloom{};
};