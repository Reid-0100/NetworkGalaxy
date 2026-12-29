#include "GalaxyRenderer.h"
#include <raymath.h>

#include <cmath>

#include <random>

#include "NetworkMonitor.h"
#include <algorithm>
#include <limits>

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

    regularFont = loadFontWithFallback("Inter-Regular.ttf");

    boldFont = loadFontWithFallback("Inter-SemiBold.ttf");

    initializeCamera();
    generateStars();
    generatePlanets();
}

GalaxyRenderer::~GalaxyRenderer()
{
    if (regularFont.texture.id != GetFontDefault().texture.id)
    {
        UnloadFont(regularFont);
    }

    if (boldFont.texture.id != GetFontDefault().texture.id)
    {
        UnloadFont(boldFont);
    }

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
    float deltaTime = GetFrameTime();

    if (!hoveredPid.has_value() && !hoveredSun)
    {
        updatePlanets(deltaTime);
    }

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

    handlePlanetHover();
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

    drawPlanets();

    EndMode3D();

    drawTooltip();

    drawNetworkOverview();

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

    for (int i = 0; i < settings.orbitCount; ++i)
    {
        float radius = settings.sunRadius
                     + (i + 1) * settings.orbitSpacing;

        DrawCircle3D(
            center,
            radius,
            Vector3{1.0f, 0.0f, 0.0f},
            90.0f,
            settings.orbitColor
        );
    }
}

void GalaxyRenderer::generatePlanets()
{
    NetworkMonitor monitor;

    auto connections = monitor.getConnections();

    auto processes = monitor.groupByProcess(connections);

    overview = {};

    overview.totalConnections = connections.size();

    for (const auto& connection : connections)
    {
        switch (connection.category)
        {
            case ConnectionCategory::Listening:
                ++overview.listening;
                break;

            case ConnectionCategory::Connecting:
                ++overview.connecting;
                break;

            case ConnectionCategory::Established:
                ++overview.established;
                break;

            case ConnectionCategory::Closing:
                ++overview.closing;
                break;

            default:
                ++overview.other;
                break;
        }
    }

    planets.clear();
    planets.reserve(processes.size());

    std::random_device rd;
    std::mt19937 generator(rd());

    std::uniform_real_distribution<float> hue(0.0f, 360.0f);
    std::uniform_real_distribution<float> saturation(0.45f, 0.85f);
    std::uniform_real_distribution<float> brightness(0.80f, 1.0f);

    for (const auto& [pid, process] : processes)
    {
        if (pid == 0)
        {
            continue;
        }

        Planet planet;

        planet.pid = pid;
        planet.processName = process.processName;
        planet.connectionCount = process.connections.size();

        float count = static_cast<float>(planet.connectionCount);

        planet.radius = (0.2f + std::log1p(count) * 0.15f)
                    * settings.planetScale;

        planets.push_back(planet);
    }

    overview.processCount = planets.size();

    std::sort(planets.begin(), planets.end(),
    [](const Planet& a, const Planet& b)
    {
        return a.pid < b.pid;
    });

    if (settings.orbitCount <= 0)
    {
        return;
    }

    for (std::size_t i = 0; i < planets.size(); ++i)
    {
        std::size_t orbitIndex = i % settings.orbitCount;

        planets[i].orbitRadius =
            settings.sunRadius
            + static_cast<float>(orbitIndex + 1)
            * settings.orbitSpacing;

        std::size_t positionIndex = i / settings.orbitCount;

        std::size_t planetsInOrbit =
            planets.size() / settings.orbitCount;

        if (orbitIndex < planets.size() % settings.orbitCount)
        {
            ++planetsInOrbit;
        }

        planets[i].orbitAngle =
            2.0f * PI * static_cast<float>(positionIndex)
            / static_cast<float>(planetsInOrbit);

        planets[i].orbitSpeed =
            settings.rotationSpeed / planets[i].orbitRadius;

        planets[i].color = ColorFromHSV(
            hue(generator),
            saturation(generator),
            brightness(generator)
        );
    }
}

void GalaxyRenderer::updatePlanets(float deltaTime)
{
    for (auto& planet : planets)
    {
        planet.orbitAngle += planet.orbitSpeed * deltaTime;

        planet.orbitAngle = std::fmod(
            planet.orbitAngle, 2.0f * PI
        );

        planet.position = Vector3{
            planet.orbitRadius * std::cos(planet.orbitAngle),
            0.0f,
            planet.orbitRadius * std::sin(planet.orbitAngle)
        };
    }
}

void GalaxyRenderer::drawPlanets()
{
    for (const auto& planet : planets)
    {
        DrawSphere(
            planet.position,
            planet.radius,
            planet.color
        );
    }
}

void GalaxyRenderer::handlePlanetHover()
{
    hoveredPid.reset();

    hoveredSun = false;

    if (!IsCursorOnScreen() ||
        IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
    {
        return;
    }

    Ray ray = GetScreenToWorldRay(
        GetMousePosition(),
        camera
    );

    float closestDistance =
        std::numeric_limits<float>::max();

    RayCollision sunCollision = GetRayCollisionSphere(
        ray,
        Vector3{0.0f, 0.0f, 0.0f},
        settings.sunRadius
    );

   if (sunCollision.hit)
    {
        closestDistance = sunCollision.distance;
        hoveredSun = true;
    }

    for (const auto& planet : planets)
    {
        RayCollision collision = GetRayCollisionSphere(
            ray,
            planet.position,
            planet.radius
        );

        if (collision.hit &&
            collision.distance < closestDistance)
        {
            closestDistance = collision.distance;
            hoveredPid = planet.pid;
            hoveredSun = false;
        }
    }
}

void GalaxyRenderer::drawTooltip()
{
    if (!hoveredPid.has_value())
    {
        return;
    }

    for (const auto& planet : planets)
    {
        if (planet.pid != hoveredPid.value())
        {
            continue;
        }

        drawInfoCard(
            planet.processName,
            planet.color,
            {
                {"Process ID", std::to_string(planet.pid)},
                {"TCP Entries", std::to_string(planet.connectionCount)}
            }
        );

        break;
    }
}

void GalaxyRenderer::drawNetworkOverview()
{
    if (!hoveredSun)
    {
        return;
    }

    drawInfoCard(
        "Local Host",
        GOLD,
        {
            {
                "Processes",
                std::to_string(overview.processCount)
            },
            {
                "TCP Entries",
                std::to_string(overview.totalConnections)
            },
            {
                "Listening",
                std::to_string(overview.listening),
                theme.listening
            },
            {
                "Connecting",
                std::to_string(overview.connecting),
                theme.connecting
            },
            {
                "Established",
                std::to_string(overview.established),
                theme.established
            },
            {
                "Closing",
                std::to_string(overview.closing),
                theme.closing
            },
            {
                "Other",
                std::to_string(overview.other),
                theme.other
            }
        }
    );
}

Font GalaxyRenderer::loadFontWithFallback(
    const std::string& filename)
{
    std::string path =
        std::string(GetApplicationDirectory())
        + "assets/fonts/"
        + filename;

    if (FileExists(path.c_str()))
    {
        Font font = LoadFontEx(
            path.c_str(),
            32,
            nullptr,
            0
        );

        if (IsFontValid(font) &&
            font.texture.id != GetFontDefault().texture.id)
        {
            SetTextureFilter(
                font.texture,
                TEXTURE_FILTER_BILINEAR
            );

            return font;
        }
    }

    TraceLog(
        LOG_WARNING,
        "Using default font: %s",
        filename.c_str()
    );

    return GetFontDefault();
}

void GalaxyRenderer::drawInfoCard(
    const std::string& title,
    Color accentColor,
    const std::vector<InfoRow>& rows)
{
    Vector2 mouse = GetMousePosition();

    // Measure title
    float titleWidth = MeasureTextEx(
        boldFont,
        title.c_str(),
        theme.titleSize,
        theme.characterSpacing
    ).x;

    float indicatorRadius = theme.titleSize * 0.3f;
    float indicatorSpace = theme.titleSize + theme.padding * 0.5f;

    // Calculate card width
    float width = std::max(
        theme.minCardWidth,
        titleWidth + theme.padding * 2 + indicatorSpace
    );

    for (const auto& row : rows)
    {
        float labelWidth = MeasureTextEx(
            regularFont,
            row.label.c_str(),
            theme.bodySize,
            theme.characterSpacing
        ).x;

        float valueWidth = MeasureTextEx(
            regularFont,
            row.value.c_str(),
            theme.bodySize,
            theme.characterSpacing
        ).x;

        float requiredWidth =
            labelWidth + valueWidth + theme.padding * 3;

        width = std::max(width, requiredWidth);
    }

    // Calculate card height
    float rowHeight = std::max(
        theme.rowHeight,
        theme.bodySize + theme.padding * 0.5f
    );

    float headerHeight = theme.titleSize + theme.padding * 2;

    float height = headerHeight
                 + static_cast<float>(rows.size()) * rowHeight
                 + theme.padding;

    // Calculate screen position
    float x = mouse.x + theme.mouseOffset;
    float y = mouse.y + theme.mouseOffset;

    if (x + width > GetScreenWidth())
    {
        x = mouse.x - width - theme.mouseOffset;
    }

    if (y + height > GetScreenHeight())
    {
        y = mouse.y - height - theme.mouseOffset;
    }

    x = Clamp(x, 0.0f,
        std::max(0.0f, GetScreenWidth() - width));

    y = Clamp(y, 0.0f,
        std::max(0.0f, GetScreenHeight() - height));

    Rectangle card = {x, y, width, height};

    // Convert pixel radius to raylib roundness
    float roundness = Clamp(
        theme.cornerRadius * 2.0f / std::min(width, height),
        0.0f,
        1.0f
    );

    // Draw background and border
    DrawRectangleRounded(
        card, roundness, 12, theme.background
    );

    DrawRectangleRoundedLinesEx(
        card, roundness, 12,
        theme.borderWidth, theme.border
    );

    // Draw title indicator
    DrawCircleV(
        Vector2{
            x + theme.padding + indicatorRadius,
            y + headerHeight * 0.5f
        },
        indicatorRadius,
        accentColor
    );

    // Draw title
    DrawTextEx(
        boldFont,
        title.c_str(),
        Vector2{
            x + theme.padding + indicatorSpace,
            y + theme.padding
        },
        theme.titleSize,
        theme.characterSpacing,
        theme.textPrimary
    );

    // Draw divider
    DrawLineV(
        Vector2{x + theme.padding, y + headerHeight},
        Vector2{x + width - theme.padding, y + headerHeight},
        theme.divider
    );

    // Draw data rows
    float currentY = y + headerHeight + theme.padding * 0.5f;

    for (const auto& row : rows)
    {
        float valueWidth = MeasureTextEx(
            regularFont,
            row.value.c_str(),
            theme.bodySize,
            theme.characterSpacing
        ).x;

        float textY = currentY
                    + (rowHeight - theme.bodySize) * 0.5f;

        DrawTextEx(
            regularFont,
            row.label.c_str(),
            Vector2{x + theme.padding, textY},
            theme.bodySize,
            theme.characterSpacing,
            theme.textSecondary
        );

        DrawTextEx(
            regularFont,
            row.value.c_str(),
            Vector2{x + width - theme.padding - valueWidth, textY},
            theme.bodySize,
            theme.characterSpacing,
            row.valueColor.value_or(theme.textPrimary)
        );

        currentY += rowHeight;
    }
}