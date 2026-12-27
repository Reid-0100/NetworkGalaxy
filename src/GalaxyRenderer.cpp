#include "GalaxyRenderer.h"
#include <raymath.h>

#include <cmath>

#include <random>

GalaxyRenderer::GalaxyRenderer(GalaxySettings initialSettings)
    : settings(initialSettings)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);

    InitWindow(
        settings.screenWidth,
        settings.screenHeight,
        "Network Galaxy"
    );

    SetTargetFPS(settings.targetFPS);

    initializeCamera();
    generateStars();
}

GalaxyRenderer::~GalaxyRenderer()
{
    CloseWindow();
}

void GalaxyRenderer::initializeCamera()
{
    Vector3 direction = Vector3Normalize(
        Vector3{15.0f, 12.0f, 20.0f}
    );

    camera.position = Vector3Scale(
        direction, settings.cameraDistance
    );

    camera.target = Vector3{0.0f, 0.0f, 0.0f};

    camera.up = Vector3{0.0f, 1.0f, 0.0f};

    camera.fovy = settings.cameraFov;

    camera.projection = CAMERA_PERSPECTIVE;
}

void GalaxyRenderer::run()
{
    while (!WindowShouldClose())
    {
        update();
        draw();
    }
}

void GalaxyRenderer::update()
{
    float wheel = GetMouseWheelMove();

    if (wheel != 0.0f)
    {
        Vector3 direction = Vector3Subtract(
            camera.position, camera.target
        );

        float distance = Vector3Length(direction);

        distance -= wheel * 2.0f;

        distance = Clamp(distance, 5.0f, 150.0f);

        direction = Vector3Normalize(direction);

        camera.position = Vector3Add(
            camera.target,
            Vector3Scale(direction, distance)
        );
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
    {
        Vector2 delta = GetMouseDelta();

        Vector3 offset = Vector3Subtract(
            camera.position, camera.target
        );

        float distance = Vector3Length(offset);

        float yaw = std::atan2(offset.x, offset.z);
        float pitch = std::asin(Clamp(offset.y / distance, -1.0f, 1.0f));

        yaw -= delta.x * 0.005f;
        pitch += delta.y * 0.005f;

        pitch = Clamp(pitch, -1.5f, 1.5f);

        offset.x = distance * std::cos(pitch) * std::sin(yaw);
        offset.y = distance * std::sin(pitch);
        offset.z = distance * std::cos(pitch) * std::cos(yaw);

        camera.position = Vector3Add(camera.target, offset);
    }
}

void GalaxyRenderer::draw()
{
    BeginDrawing();

    ClearBackground(settings.backgroundColor);

    BeginMode3D(camera);

    drawStars();

    drawOrbits();

    DrawSphere(Vector3{0.0f, 0.0f, 0.0f},
               settings.sunRadius, GOLD);

    EndMode3D();

    DrawFPS(10, 10);

    EndDrawing();
}

void GalaxyRenderer::generateStars()
{
    stars.clear();
    stars.reserve(settings.starCount);

    std::mt19937 generator(42);

    std::uniform_real_distribution<float> random01(0.0f, 1.0f);

    for (int i = 0; i < settings.starCount; ++i)
    {
        float theta = random01(generator) * 2.0f * PI;
        float y = random01(generator) * 2.0f - 1.0f;
        float r = std::sqrt(1.0f - y * y);

        float radius = 300.0f;

        Star star;

        star.position = Vector3{
            radius * r * std::cos(theta),
            radius * y,
            radius * r * std::sin(theta)
        };

        unsigned char brightness =
            static_cast<unsigned char>(
                100 + random01(generator) * 155
            );

        star.color = Color{
            brightness,
            brightness,
            255,
            255
        };

        star.size = 0.1f + random01(generator) * 0.4f;

        stars.push_back(star);
    }
}

void GalaxyRenderer::drawStars()
{
    for (const auto& star : stars)
    {
        Vector3 position = Vector3Add(
            camera.position,
            star.position
        );

        DrawSphereEx(
            position,
            star.size,
            3,
            6,
            star.color
        );
    }
}


void GalaxyRenderer::drawOrbits()
{
    Vector3 center = {0.0f, 0.0f, 0.0f};

    Color orbitColor = {100, 150, 220, 65};

    for (int i = 0; i < 5; ++i)
    {
        float radius = settings.sunRadius
                     + (i + 1) * 2.5f * settings.orbitSpacing;

        DrawCircle3D(
            center,
            radius,
            Vector3{1.0f, 0.0f, 0.0f},
            90.0f,
            orbitColor
        );
    }
}