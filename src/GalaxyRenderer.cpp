#include "GalaxyRenderer.h"
#include <raymath.h>

#include <cmath>

#include <random>

#include "NetworkMonitor.h"
#include <algorithm>
#include <limits>

#include <iostream>
#include <unordered_set>
#include <vector>
#include <utility>
#include <tuple>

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
    initializePlanetLighting();
    initializeSunShader();
    initializeBackgroundShader();
    initializeBloomShaders();

}

GalaxyRenderer::~GalaxyRenderer()
{
    // Release bloom render textures
    releaseBloomTextures();
    // Release bloom shaders
    releaseBloomShaders();

    // Release cached background texture
    releaseBackgroundCache();

    if (backgroundShaderReady)
    {
        UnloadShader(backgroundShader);
        backgroundShaderReady = false;
    }

    if (sunShaderReady)
    {
        UnloadShader(sunShader);
        sunShaderReady = false;
    }

    if (planetLightingReady)
    {
        UnloadModel(planetModel);
        UnloadShader(planetShader);

        planetLightingReady = false;
    }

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

void GalaxyRenderer::initializePlanetLighting()
{
    const std::string shaderDirectory =
        std::string(GetApplicationDirectory())
        + "assets/shaders/";

    const std::string vertexPath =
        shaderDirectory + "planet.vs";

    const std::string fragmentPath =
        shaderDirectory + "planet.fs";

    // Check shader files
    if (!FileExists(vertexPath.c_str()) ||
        !FileExists(fragmentPath.c_str()))
    {
        TraceLog(
            LOG_WARNING,
            "Planet shader files not found"
        );

        return;
    }

    // Load shader
    planetShader = LoadShader(
        vertexPath.c_str(),
        fragmentPath.c_str()
    );

    if (!IsShaderValid(planetShader))
    {
        TraceLog(
            LOG_WARNING,
            "Failed to load planet shader"
        );

        return;
    }

    // Get uniform locations
    const int lightPositionLoc =
        GetShaderLocation(planetShader, "lightPosition");

    viewPositionLoc =
        GetShaderLocation(planetShader, "viewPosition");

    // Cache planet material uniform locations
    planetTypeLoc =
        GetShaderLocation(planetShader, "planetType");

    textureSeedLoc =
        GetShaderLocation(planetShader, "textureSeed");

    rotationAngleLoc =
        GetShaderLocation(planetShader, "rotationAngle");

    const int lightColorLoc =
        GetShaderLocation(planetShader, "lightColor");

    const int ambientLoc =
        GetShaderLocation(planetShader, "ambientStrength");

    const int diffuseLoc =
        GetShaderLocation(planetShader, "diffuseStrength");

    const int specularLoc =
        GetShaderLocation(planetShader, "specularStrength");

    const int shininessLoc =
        GetShaderLocation(planetShader, "shininess");

    const int rimStrengthLoc =
        GetShaderLocation(planetShader, "rimStrength");

    const int rimPowerLoc =
        GetShaderLocation(planetShader, "rimPower");

    // Validate uniform locations
    if (lightPositionLoc < 0 ||
        viewPositionLoc < 0 ||
        planetTypeLoc < 0 ||
        textureSeedLoc < 0 ||
        rotationAngleLoc < 0 ||
        lightColorLoc < 0 ||
        ambientLoc < 0 ||
        diffuseLoc < 0 ||
        specularLoc < 0 ||
        shininessLoc < 0 ||
        rimStrengthLoc < 0 ||
        rimPowerLoc < 0)
    {
        TraceLog(
            LOG_WARNING,
            "Missing planet shader uniforms"
        );

        UnloadShader(planetShader);
        planetShader = {};

        return;
    }

    // Central star position
    const Vector3 lightPosition{
        0.0f, 0.0f, 0.0f
    };

    const auto& lighting = settings.lighting;

    // Convert RGB values to normalized floats
    const Vector3 lightColor{
        lighting.lightColor.r / 255.0f,
        lighting.lightColor.g / 255.0f,
        lighting.lightColor.b / 255.0f
    };

    // Upload lighting parameters to GPU
    SetShaderValue(
        planetShader,
        lightPositionLoc,
        &lightPosition,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        planetShader,
        lightColorLoc,
        &lightColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        planetShader,
        ambientLoc,
        &lighting.ambientStrength,
        SHADER_UNIFORM_FLOAT
    );

    SetShaderValue(
        planetShader,
        diffuseLoc,
        &lighting.diffuseStrength,
        SHADER_UNIFORM_FLOAT
    );

    SetShaderValue(
        planetShader,
        specularLoc,
        &lighting.specularStrength,
        SHADER_UNIFORM_FLOAT
    );

    SetShaderValue(
        planetShader,
        shininessLoc,
        &lighting.shininess,
        SHADER_UNIFORM_FLOAT
    );

    SetShaderValue(
        planetShader,
        rimStrengthLoc,
        &lighting.rimStrength,
        SHADER_UNIFORM_FLOAT
    );

    SetShaderValue(
        planetShader,
        rimPowerLoc,
        &lighting.rimPower,
        SHADER_UNIFORM_FLOAT
    );

    // Generate a shared sphere mesh
    constexpr int sphereRings = 24;
    constexpr int sphereSlices = 32;

    Mesh sphereMesh = GenMeshSphere(
        1.0f,
        sphereRings,
        sphereSlices
    );

    planetModel = LoadModelFromMesh(sphereMesh);

    if (!IsModelValid(planetModel))
    {
        TraceLog(
            LOG_WARNING,
            "Failed to create planet model"
        );

        UnloadModel(planetModel);
        UnloadShader(planetShader);

        planetModel = {};
        planetShader = {};

        return;
    }

    // Bind shader to model material
    planetModel.materials[0].shader = planetShader;

    planetLightingReady = true;

    TraceLog(
        LOG_INFO,
        "Planet lighting initialized successfully"
    );
}

void GalaxyRenderer::initializeSunShader()
{
    if (!planetLightingReady)
    {
        return;
    }

    const std::string shaderDirectory =
        std::string(GetApplicationDirectory())
        + "assets/shaders/";

    const std::string vertexPath =
        shaderDirectory + "planet.vs";

    const std::string fragmentPath =
        shaderDirectory + "sun.fs";

    if (!FileExists(vertexPath.c_str()) ||
        !FileExists(fragmentPath.c_str()))
    {
        TraceLog(LOG_WARNING, "Sun shader files not found");
        return;
    }

    sunShader = LoadShader(
        vertexPath.c_str(),
        fragmentPath.c_str()
    );

    if (!IsShaderValid(sunShader))
    {
        TraceLog(LOG_WARNING, "Failed to load sun shader");
        return;
    }

    sunViewPositionLoc =
        GetShaderLocation(sunShader, "viewPosition");

    sunTimeLoc =
        GetShaderLocation(sunShader, "time");

    const int coreColorLoc =
        GetShaderLocation(sunShader, "coreColor");

    const int surfaceColorLoc =
        GetShaderLocation(sunShader, "surfaceColor");

    const int edgeColorLoc =
        GetShaderLocation(sunShader, "edgeColor");

    const int intensityLoc =
        GetShaderLocation(sunShader, "intensity");

    if (sunViewPositionLoc < 0 ||
        sunTimeLoc < 0 ||
        coreColorLoc < 0 ||
        surfaceColorLoc < 0 ||
        edgeColorLoc < 0 ||
        intensityLoc < 0)
    {
        TraceLog(LOG_WARNING, "Missing sun shader uniforms");

        UnloadShader(sunShader);
        sunShader = {};

        return;
    }

    // Convert RGB to normalized values
    auto normalizeColor = [](Color color)
    {
        return Vector3{
            color.r / 255.0f,
            color.g / 255.0f,
            color.b / 255.0f
        };
    };

    const auto& sun = settings.sun;

    const Vector3 coreColor =
        normalizeColor(sun.coreColor);

    const Vector3 surfaceColor =
        normalizeColor(sun.surfaceColor);

    const Vector3 edgeColor =
        normalizeColor(sun.edgeColor);

    SetShaderValue(
        sunShader,
        coreColorLoc,
        &coreColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        sunShader,
        surfaceColorLoc,
        &surfaceColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        sunShader,
        edgeColorLoc,
        &edgeColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        sunShader,
        intensityLoc,
        &sun.intensity,
        SHADER_UNIFORM_FLOAT
    );

    sunShaderReady = true;

    TraceLog(
        LOG_INFO,
        "Sun shader initialized successfully"
    );
}

void GalaxyRenderer::initializeBackgroundShader()
{
    if (!settings.background.enabled)
    {
        return;
    }

    const std::string fragmentPath =
        std::string(GetApplicationDirectory())
        + "assets/shaders/background.fs";

    if (!FileExists(fragmentPath.c_str()))
    {
        TraceLog(
            LOG_WARNING,
            "Background shader file not found"
        );

        return;
    }

    backgroundShader = LoadShader(
        nullptr,
        fragmentPath.c_str()
    );

    if (!IsShaderValid(backgroundShader))
    {
        TraceLog(
            LOG_WARNING,
            "Failed to load background shader"
        );

        return;
    }

    // Get uniform locations
    backgroundResolutionLoc =
        GetShaderLocation(backgroundShader, "resolution");

    const int topColorLoc =
        GetShaderLocation(backgroundShader, "topColor");

    const int middleColorLoc =
        GetShaderLocation(backgroundShader, "middleColor");

    const int bottomColorLoc =
        GetShaderLocation(backgroundShader, "bottomColor");

    const int gradientLoc =
        GetShaderLocation(backgroundShader, "gradientStrength");

    const int vignetteLoc =
        GetShaderLocation(backgroundShader, "vignetteStrength");

    // Validate uniforms
    if (backgroundResolutionLoc < 0 ||
        topColorLoc < 0 ||
        middleColorLoc < 0 ||
        bottomColorLoc < 0 ||
        gradientLoc < 0 ||
        vignetteLoc < 0)
    {
        TraceLog(
            LOG_WARNING,
            "Missing background shader uniforms"
        );

        UnloadShader(backgroundShader);
        backgroundShader = {};

        return;
    }

    auto normalizeColor = [](Color color)
    {
        return Vector3{
            color.r / 255.0f,
            color.g / 255.0f,
            color.b / 255.0f
        };
    };

    const auto& background = settings.background;

    const Vector3 topColor =
        normalizeColor(background.topColor);

    const Vector3 middleColor =
        normalizeColor(background.middleColor);

    const Vector3 bottomColor =
        normalizeColor(background.bottomColor);

    // Upload background colors
    SetShaderValue(
        backgroundShader,
        topColorLoc,
        &topColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        backgroundShader,
        middleColorLoc,
        &middleColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        backgroundShader,
        bottomColorLoc,
        &bottomColor,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        backgroundShader,
        gradientLoc,
        &background.gradientStrength,
        SHADER_UNIFORM_FLOAT
    );

    SetShaderValue(
        backgroundShader,
        vignetteLoc,
        &background.vignetteStrength,
        SHADER_UNIFORM_FLOAT
    );

    backgroundShaderReady = true;

    TraceLog(
        LOG_INFO,
        "Background shader initialized successfully"
    );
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
    networkWorker.start();

    while (!WindowShouldClose())
    {
        update();
        draw();
    }

    networkWorker.stop();
}

void GalaxyRenderer::update()
{

    auto frame = networkWorker.getLatestFrame();

    if (frame && frame->frameId != lastFrameId)
    {
        if (lastFrameId == 0)
        {
            generatePlanets(*frame);
            updatePlanets(0.0f);
        }
        else if (frame->frameId == lastFrameId + 1)
        {
            processNetworkEvents(*frame);
        }
        else
        {
            // Skip stale animations after missed snapshots
            syncPlanets(*frame);
        }

        lastFrameId = frame->frameId;

        overview = frame->overview;

    }

    float deltaTime = GetFrameTime();
    updateParticles(deltaTime);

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

void GalaxyRenderer::applyBloom()
{
    if (!bloomShadersReady ||
        !bloomTexturesReady)
    {
        return;
    }

    // Draw a render texture with vertical correction
    auto drawRenderTexture = [](
        const RenderTexture2D& source,
        int width,
        int height)
    {
        Rectangle sourceRect{
            0.0f,
            0.0f,
            static_cast<float>(source.texture.width),
            -static_cast<float>(source.texture.height)
        };

        Rectangle destinationRect{
            0.0f,
            0.0f,
            static_cast<float>(width),
            static_cast<float>(height)
        };

        DrawTexturePro(
            source.texture,
            sourceRect,
            destinationRect,
            Vector2{0.0f, 0.0f},
            0.0f,
            WHITE
        );
    };

    const int blurWidth =
        bloomTextureA.texture.width;

    const int blurHeight =
        bloomTextureA.texture.height;

    // Pass 1: Extract bright regions
    BeginTextureMode(bloomTextureA);

    ClearBackground(BLACK);

    BeginShaderMode(bloomExtractShader);

    drawRenderTexture(
        sceneTexture,
        blurWidth,
        blurHeight
    );

    EndShaderMode();

    EndTextureMode();

    // Pass 2: Gaussian blur
    const int iterations = std::max(
        1,
        settings.bloom.blurIterations
    );

    const Vector2 horizontal{
        1.0f,
        0.0f
    };

    const Vector2 vertical{
        0.0f,
        1.0f
    };

    for (int i = 0; i < iterations; ++i)
    {
        // Horizontal blur: A -> B
        BeginTextureMode(bloomTextureB);

        ClearBackground(BLACK);

        BeginShaderMode(bloomBlurShader);

        SetShaderValue(
            bloomBlurShader,
            bloomDirectionLoc,
            &horizontal,
            SHADER_UNIFORM_VEC2
        );

        drawRenderTexture(
            bloomTextureA,
            blurWidth,
            blurHeight
        );

        EndShaderMode();

        EndTextureMode();

        // Vertical blur: B -> A
        BeginTextureMode(bloomTextureA);

        ClearBackground(BLACK);

        BeginShaderMode(bloomBlurShader);

        SetShaderValue(
            bloomBlurShader,
            bloomDirectionLoc,
            &vertical,
            SHADER_UNIFORM_VEC2
        );

        drawRenderTexture(
            bloomTextureB,
            blurWidth,
            blurHeight
        );

        EndShaderMode();

        EndTextureMode();
    }

    // Pass 3: Combine scene and bloom
    BeginShaderMode(bloomCombineShader);

    SetShaderValueTexture(
        bloomCombineShader,
        bloomTextureLoc,
        bloomTextureA.texture
    );

    drawRenderTexture(
        sceneTexture,
        GetScreenWidth(),
        GetScreenHeight()
    );

    EndShaderMode();
}

void GalaxyRenderer::draw()
{
    const int width = GetRenderWidth();
    const int height = GetRenderHeight();

    const bool validSize =
        width > 0 &&
        height > 0 &&
        !IsWindowMinimized();

    // Rebuild static background cache
    if (backgroundShaderReady &&
        settings.background.enabled &&
        validSize)
    {
        if (cachedBackgroundWidth != width ||
            cachedBackgroundHeight != height)
        {
            rebuildBackgroundCache();

            if (!backgroundCacheReady)
            {
                cachedBackgroundWidth = width;
                cachedBackgroundHeight = height;
            }
        }
    }

    // Rebuild bloom render textures
    if (settings.bloom.enabled &&
        bloomShadersReady &&
        validSize)
    {
        if (bloomWidth != width ||
            bloomHeight != height)
        {
            rebuildBloomTextures();

            // Avoid repeated allocation attempts
            if (!bloomTexturesReady)
            {
                bloomWidth = width;
                bloomHeight = height;
            }
        }
    }

    // Determine whether bloom is available
    const bool useBloom =
        settings.bloom.enabled &&
        bloomShadersReady &&
        bloomTexturesReady &&
        bloomWidth == width &&
        bloomHeight == height &&
        validSize;

    BeginDrawing();

    ClearBackground(settings.backgroundColor);

    // Render the scene into an off-screen texture
    if (useBloom)
    {
        BeginTextureMode(sceneTexture);

        ClearBackground(settings.backgroundColor);
    }

    // Render background
    drawBackground();
    drawStars();
    drawSunGlow();

    // Render 3D scene
    BeginMode3D(camera);

    if (settings.showOrbits)
    {
        drawOrbits();
    }

    drawSun();
    drawPlanets();
    drawPlanetRings();
    drawParticles();

    EndMode3D();

    // Apply bloom post-processing
    if (useBloom)
    {
        EndTextureMode();

        applyBloom();
    }

    // Render UI after post-processing
    drawTooltip();
    drawNetworkOverview();

    #ifdef _DEBUG
    DrawFPS(10, 10);
    #endif

    EndDrawing();
}

void GalaxyRenderer::generateStars()
{
    stars.clear();
    stars.reserve(settings.starCount);

    std::mt19937 generator(42);

    std::uniform_real_distribution<float> random01(0.0f, 1.0f);
    std::normal_distribution<float> clusterOffset(0.0f, 0.035f);

    constexpr float skyRadius = 300.0f;
    constexpr int clusterCount = 35;
    constexpr float clusterProbability = 0.20f;

    auto randomDirection = [&]()
    {
        float theta = random01(generator) * 2.0f * PI;
        float y = random01(generator) * 2.0f - 1.0f;
        float r = std::sqrt(1.0f - y * y);

        return Vector3{
            r * std::cos(theta),
            y,
            r * std::sin(theta)
        };
    };

    // Generate star cluster centers
    std::array<Vector3, clusterCount> clusters{};

    for (auto& center : clusters)
    {
        center = randomDirection();
    }

    for (int i = 0; i < settings.starCount; ++i)
    {
        Star star{};
        Vector3 direction{};

        // Generate clustered or independent stars
        if (random01(generator) < clusterProbability)
        {
            std::uniform_int_distribution<int> selectCluster(
                0, clusterCount - 1
            );

            Vector3 center = clusters[selectCluster(generator)];

            direction = Vector3Normalize(Vector3{
                center.x + clusterOffset(generator),
                center.y + clusterOffset(generator),
                center.z + clusterOffset(generator)
            });
        }
        else
        {
            direction = randomDirection();
        }

        star.position = Vector3Scale(direction, skyRadius);

        // Most stars are dim, only a few are bright
        float intensity = std::pow(random01(generator), 3.0f);

        float brightness = 0.30f + intensity * 0.70f;

        // Natural stellar color variation
        float temperature = random01(generator);

        Color baseColor{};

        if (temperature < 0.65f)
        {
            baseColor = Color{245, 245, 255, 255};
        }
        else if (temperature < 0.85f)
        {
            baseColor = Color{185, 210, 255, 255};
        }
        else if (temperature < 0.97f)
        {
            baseColor = Color{255, 230, 195, 255};
        }
        else
        {
            baseColor = Color{255, 185, 145, 255};
        }

        star.color = Color{
            static_cast<unsigned char>(baseColor.r * brightness),
            static_cast<unsigned char>(baseColor.g * brightness),
            static_cast<unsigned char>(baseColor.b * brightness),
            255
        };

        star.size = 0.12f + intensity * 0.45f;

        stars.push_back(star);
    }
}

void GalaxyRenderer::drawStars()
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();

    const Vector3 forward = Vector3Normalize(
        Vector3Subtract(camera.target, camera.position)
    );

    const float scale = static_cast<float>(height) / 1080.0f;

    BeginBlendMode(BLEND_ADDITIVE);

    for (const auto& star : stars)
    {
        // Skip stars behind the camera
        if (Vector3DotProduct(forward, star.position) <= 0.0f)
        {
            continue;
        }

        Vector3 worldPosition = Vector3Add(
            camera.position,
            star.position
        );

        Vector2 screenPosition = GetWorldToScreen(
            worldPosition,
            camera
        );

        // Skip stars outside the viewport
        if (screenPosition.x < -10.0f ||
            screenPosition.x > width + 10.0f ||
            screenPosition.y < -10.0f ||
            screenPosition.y > height + 10.0f)
        {
            continue;
        }

        float radius = std::max(
            0.6f,
            star.size * 3.0f * scale
        );

        // Soft glow for bright stars
        if (star.size > 0.48f)
        {
            DrawCircleGradient(
                screenPosition,
                radius * 4.0f,
                Fade(star.color, 0.20f),
                Fade(star.color, 0.0f)
            );
        }

        // Star core
        if (radius < 0.9f)
        {
            DrawPixelV(screenPosition, star.color);
        }
        else
        {
            DrawCircleV(
                screenPosition,
                radius,
                star.color
            );
        }
    }

    EndBlendMode();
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

void GalaxyRenderer::updatePlanetData(
    Planet& planet,
    const ProcessInfo& process)
{
    planet.processName = process.processName;
    planet.connectionCount = process.connections.size();

    // Reset statistics
    planet.tcpCount = 0;
    planet.udpCount = 0;
    planet.ipv4Count = 0;
    planet.ipv6Count = 0;

    // Calculate protocol statistics
    for (const auto& connection : process.connections)
    {
        if (connection.protocol == TransportProtocol::Tcp)
        {
            ++planet.tcpCount;
        }
        else
        {
            ++planet.udpCount;
        }

        if (connection.ipVersion == IpVersion::V4)
        {
            ++planet.ipv4Count;
        }
        else
        {
            ++planet.ipv6Count;
        }
    }

    // Calculate planet radius
    const float count =
        static_cast<float>(planet.connectionCount);

    planet.radius =
        (0.2f + std::log1p(count) * 0.15f)
        * settings.planetScale;
}

void GalaxyRenderer::initializePlanetMaterial(
    Planet& planet) const
{
    static thread_local std::mt19937 generator(
        std::random_device{}()
    );

    const std::size_t typeCount =
        static_cast<std::size_t>(PlanetType::Count);

    const std::size_t colorCount =
        settings.planetColors.size();

    const std::size_t combinationCount =
        typeCount * colorCount;

    // Count existing material combinations
    std::vector<std::size_t> usageCount(
        combinationCount,
        0
    );

    for (const auto& existing : planets)
    {
        if (&existing == &planet ||
            !existing.colorIndex.has_value())
        {
            continue;
        }

        const std::size_t typeIndex =
            static_cast<std::size_t>(existing.type);

        const std::size_t paletteIndex =
            existing.colorIndex.value();

        if (typeIndex >= typeCount ||
            paletteIndex >= colorCount)
        {
            continue;
        }

        const std::size_t combinationIndex =
            typeIndex * colorCount + paletteIndex;

        ++usageCount[combinationIndex];
    }

    // Find the least-used combination count
    const std::size_t minimumUsage =
        *std::min_element(
            usageCount.begin(),
            usageCount.end()
        );

    // Each group of four colors belongs to one color family
    constexpr std::size_t colorsPerFamily = 4;

    static_assert(
        std::tuple_size_v<decltype(settings.planetColors)>
        % colorsPerFamily == 0
    );

    std::vector<std::size_t> available;

    available.reserve(combinationCount);

    std::size_t bestFamilyUsage =
        std::numeric_limits<std::size_t>::max();

    // Evaluate material and color family combinations
    for (std::size_t first = 0;
        first < combinationCount;
        first += colorsPerFamily)
    {
        const auto end = first + colorsPerFamily;

        std::size_t familyUsage = 0;

        // Count usage within the same color family
        for (auto i = first; i < end; ++i)
        {
            familyUsage += usageCount[i];
        }

        // Select the least-used family
        for (auto i = first; i < end; ++i)
        {
            if (usageCount[i] != minimumUsage ||
                familyUsage > bestFamilyUsage)
            {
                continue;
            }

            if (familyUsage < bestFamilyUsage)
            {
                bestFamilyUsage = familyUsage;
                available.clear();
            }

            available.push_back(i);
        }
    }

    // Randomly select an available combination
    std::uniform_int_distribution<std::size_t> select(
        0,
        available.size() - 1
    );

    const std::size_t selected =
        available[select(generator)];

    // Decode material type and palette index
    planet.type = static_cast<PlanetType>(
        selected / colorCount
    );

    planet.colorIndex = selected % colorCount;

    // Get base color
    const Color baseColor =
        settings.planetColors.at(
            planet.colorIndex.value()
        );

    // Apply subtle natural color variation
    Vector3 hsv = ColorToHSV(baseColor);

    std::uniform_real_distribution<float> variation(
        -1.0f,
        1.0f
    );

    hsv.x += variation(generator)
        * settings.planetHueVariation;

    hsv.y += variation(generator)
        * settings.planetSaturationVariation;

    hsv.z += variation(generator)
        * settings.planetBrightnessVariation;

    hsv.x = std::fmod(hsv.x + 360.0f, 360.0f);

    hsv.y = std::clamp(hsv.y, 0.0f, 1.0f);
    hsv.z = std::clamp(hsv.z, 0.0f, 1.0f);

    planet.color = ColorFromHSV(
        hsv.x,
        hsv.y,
        hsv.z
    );

    // Independent texture seed
    std::uniform_real_distribution<float> seedDistribution(
        0.0f,
        1000.0f
    );

    planet.textureSeed = seedDistribution(generator);

    // Random initial rotation
    std::uniform_real_distribution<float> angleDistribution(
        0.0f,
        2.0f * PI
    );

    planet.rotationAngle = angleDistribution(generator);

    // Independent rotation speed
    std::uniform_real_distribution<float> speedDistribution(
        0.03f,
        0.15f
    );

    planet.rotationSpeed = speedDistribution(generator);

    // Generate planetary ring
    initializePlanetRing(planet);
}

void GalaxyRenderer::initializePlanetRing(
    Planet& planet) const
{
    planet.ring.reset();

    if (!settings.rings.enabled)
    {
        return;
    }

    static thread_local std::mt19937 generator(
        std::random_device{}()
    );

    const auto& config = settings.rings;

    // Determine ring probability
    float probability = 0.0f;

    switch (planet.type)
    {
        case PlanetType::GasGiant:
            probability = config.gasGiantProbability;
            break;

        case PlanetType::IceGiant:
            probability = config.iceGiantProbability;
            break;

        case PlanetType::Ice:
            probability = config.iceProbability;
            break;

        case PlanetType::Metallic:
            probability = config.metallicProbability;
            break;

        default:
            return;
    }

    std::uniform_real_distribution<float> random01(
        0.0f,
        1.0f
    );

    if (random01(generator) >= probability)
    {
        return;
    }

    PlanetRing ring{};

    // Random ring width
    std::uniform_real_distribution<float> radiusDistribution(
        config.minOuterRadiusRatio,
        config.maxOuterRadiusRatio
    );

    ring.innerRadiusRatio = config.innerRadiusRatio;
    ring.outerRadiusRatio = radiusDistribution(generator);

    // Random inclination
    std::uniform_real_distribution<float> tiltDistribution(
        config.minTilt,
        config.maxTilt
    );

    ring.tilt = tiltDistribution(generator);

    // Random orientation
    std::uniform_real_distribution<float> rotationDistribution(
        0.0f,
        360.0f
    );

    ring.rotation = rotationDistribution(generator);

    // Generate a softer version of the planet color
    Vector3 hsv = ColorToHSV(planet.color);

    hsv.y *= 0.35f;

    hsv.z = std::clamp(
        hsv.z * 1.25f,
        0.65f,
        1.0f
    );

    ring.color = ColorFromHSV(
        hsv.x,
        hsv.y,
        hsv.z
    );

    ring.opacity = config.opacity;

    // Attach ring to planet
    planet.ring = ring;
}

void GalaxyRenderer::generatePlanets(const NetworkFrame& frame)
{
    const auto& processes = frame.processes;

    planets.clear();
    planets.reserve(processes.size());


    for (const auto& [pid, process] : processes)
    {
        if (pid == 0)
        {
            continue;
        }

        Planet planet;

        planet.pid = pid;
        updatePlanetData(planet, process);

        planets.push_back(planet);
    }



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

        initializePlanetMaterial(planets[i]);
    }
}

void GalaxyRenderer::addMissingPlanets(
    const NetworkFrame& frame)
{
    if (settings.orbitCount <= 0 ||
        settings.orbitSpacing <= 0.0f)
    {
        return;
    }

    std::unordered_set<std::uint32_t> existingPids;

    existingPids.reserve(planets.size());

    for (const auto& planet : planets)
    {
        existingPids.insert(planet.pid);
    }

    std::vector<std::uint32_t> missingPids;

    for (const auto& [pid, process] : frame.processes)
    {
        if (pid != 0 && !existingPids.contains(pid))
        {
            missingPids.push_back(pid);
        }
    }

    if (missingPids.empty())
    {
        return;
    }

    std::sort(missingPids.begin(), missingPids.end());

    std::vector<std::vector<float>> orbitAngles(
        settings.orbitCount
    );

    constexpr float fullCircle = 2.0f * PI;

    for (const auto& planet : planets)
    {
        const int orbitIndex =
            static_cast<int>(std::lround(
                (planet.orbitRadius - settings.sunRadius)
                / settings.orbitSpacing
            )) - 1;

        if (orbitIndex >= 0 &&
            orbitIndex < settings.orbitCount)
        {
            float angle = std::fmod(
                planet.orbitAngle, fullCircle
            );

            if (angle < 0.0f)
            {
                angle += fullCircle;
            }

            orbitAngles[orbitIndex].push_back(angle);
        }
    }

    for (const auto pid : missingPids)
    {
        const auto& process = frame.processes.at(pid);

        auto orbitIt = std::min_element(
            orbitAngles.begin(),
            orbitAngles.end(),
            [](const auto& a, const auto& b)
            {
                return a.size() < b.size();
            }
        );

        const auto orbitIndex =
            static_cast<std::size_t>(
                orbitIt - orbitAngles.begin()
            );

        auto& angles = *orbitIt;

        float newAngle = 0.0f;

        if (!angles.empty())
        {
            std::sort(angles.begin(), angles.end());

            float largestGap = 0.0f;

            for (std::size_t i = 0; i < angles.size(); ++i)
            {
                const float current = angles[i];

                const float next =
                    (i + 1 < angles.size())
                    ? angles[i + 1]
                    : angles.front() + fullCircle;

                const float gap = next - current;

                if (gap > largestGap)
                {
                    largestGap = gap;

                    newAngle = std::fmod(
                        current + gap * 0.5f,
                        fullCircle
                    );
                }
            }
        }

        Planet planet{};

        planet.pid = pid;
        updatePlanetData(planet, process);

        planet.orbitRadius =
            settings.sunRadius
            + static_cast<float>(orbitIndex + 1)
            * settings.orbitSpacing;

        planet.orbitAngle = newAngle;

        planet.orbitSpeed =
            settings.rotationSpeed / planet.orbitRadius;

        initializePlanetMaterial(planet);

        angles.push_back(newAngle);

        planets.push_back(std::move(planet));
    }

    updatePlanets(0.0f);
}

void GalaxyRenderer::updatePlanets(float deltaTime)
{
    for (auto& planet : planets)
    {
        // Update planet self-rotation
        planet.rotationAngle +=
            planet.rotationSpeed * deltaTime;

        // Keep rotation angle within [0, 2蟺)
        planet.rotationAngle = std::fmod(
            planet.rotationAngle,
            2.0f * PI
        );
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

void GalaxyRenderer::drawSun()
{
    const Vector3 center{0.0f, 0.0f, 0.0f};

    if (!sunShaderReady)
    {
        DrawSphere(
            center,
            settings.sunRadius,
            GOLD
        );

        return;
    }

    const float time =
        static_cast<float>(GetTime())
        * settings.sun.animationSpeed;

    SetShaderValue(
        sunShader,
        sunViewPositionLoc,
        &camera.position,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        sunShader,
        sunTimeLoc,
        &time,
        SHADER_UNIFORM_FLOAT
    );

    // Temporarily switch to the sun shader
    Shader originalShader =
        planetModel.materials[0].shader;

    planetModel.materials[0].shader = sunShader;

    DrawModel(
        planetModel,
        center,
        settings.sunRadius,
        WHITE
    );

    // Restore the planet shader
    planetModel.materials[0].shader = originalShader;
}

void GalaxyRenderer::releaseBloomShaders()
{
    if (bloomExtractShader.id != 0)
    {
        UnloadShader(bloomExtractShader);
        bloomExtractShader = {};
    }

    if (bloomBlurShader.id != 0)
    {
        UnloadShader(bloomBlurShader);
        bloomBlurShader = {};
    }

    if (bloomCombineShader.id != 0)
    {
        UnloadShader(bloomCombineShader);
        bloomCombineShader = {};
    }

    bloomThresholdLoc = -1;
    bloomDirectionLoc = -1;
    bloomIntensityLoc = -1;
    bloomTextureLoc = -1;

    bloomShadersReady = false;
}

void GalaxyRenderer::initializeBloomShaders()
{
    if (!settings.bloom.enabled)
    {
        return;
    }

    // Locate shader directory
    const std::string shaderDirectory =
        std::string(GetApplicationDirectory())
        + "assets/shaders/";

    const std::string extractPath =
        shaderDirectory + "bloom_extract.fs";

    const std::string blurPath =
        shaderDirectory + "bloom_blur.fs";

    const std::string combinePath =
        shaderDirectory + "bloom_combine.fs";

    // Check shader files
    if (!FileExists(extractPath.c_str()) ||
        !FileExists(blurPath.c_str()) ||
        !FileExists(combinePath.c_str()))
    {
        TraceLog(
            LOG_WARNING,
            "Bloom shader files not found"
        );

        return;
    }

    // Load fragment shaders
    bloomExtractShader = LoadShader(
        nullptr,
        extractPath.c_str()
    );

    bloomBlurShader = LoadShader(
        nullptr,
        blurPath.c_str()
    );

    bloomCombineShader = LoadShader(
        nullptr,
        combinePath.c_str()
    );

    // Validate shaders
    if (!IsShaderValid(bloomExtractShader) ||
        !IsShaderValid(bloomBlurShader) ||
        !IsShaderValid(bloomCombineShader))
    {
        TraceLog(
            LOG_WARNING,
            "Failed to load bloom shaders"
        );

        releaseBloomShaders();

        return;
    }

    // Cache uniform locations
    bloomThresholdLoc = GetShaderLocation(
        bloomExtractShader,
        "threshold"
    );

    bloomDirectionLoc = GetShaderLocation(
        bloomBlurShader,
        "direction"
    );

    bloomIntensityLoc = GetShaderLocation(
        bloomCombineShader,
        "intensity"
    );

    bloomTextureLoc = GetShaderLocation(
        bloomCombineShader,
        "bloomTexture"
    );

    // Validate uniform locations
    if (bloomThresholdLoc < 0 ||
        bloomDirectionLoc < 0 ||
        bloomIntensityLoc < 0 ||
        bloomTextureLoc < 0)
    {
        TraceLog(
            LOG_WARNING,
            "Bloom shader uniforms not found"
        );

        releaseBloomShaders();

        return;
    }

    // Upload brightness threshold
    SetShaderValue(
        bloomExtractShader,
        bloomThresholdLoc,
        &settings.bloom.threshold,
        SHADER_UNIFORM_FLOAT
    );

    // Upload bloom intensity
    SetShaderValue(
        bloomCombineShader,
        bloomIntensityLoc,
        &settings.bloom.intensity,
        SHADER_UNIFORM_FLOAT
    );

    bloomShadersReady = true;

    TraceLog(
        LOG_INFO,
        "Bloom shaders initialized successfully"
    );
}

void GalaxyRenderer::releaseBloomTextures()
{
    if (sceneTexture.id != 0)
    {
        UnloadRenderTexture(sceneTexture);
        sceneTexture = {};
    }

    if (bloomTextureA.id != 0)
    {
        UnloadRenderTexture(bloomTextureA);
        bloomTextureA = {};
    }

    if (bloomTextureB.id != 0)
    {
        UnloadRenderTexture(bloomTextureB);
        bloomTextureB = {};
    }

    bloomTexturesReady = false;

    bloomWidth = 0;
    bloomHeight = 0;
}

void GalaxyRenderer::rebuildBloomTextures()
{
    if (!settings.bloom.enabled ||
        !bloomShadersReady)
    {
        return;
    }

    const int width = GetRenderWidth();
    const int height = GetRenderHeight();

    // Avoid invalid texture dimensions
    if (width <= 0 || height <= 0)
    {
        return;
    }

    // Calculate downsampled resolution
    const int factor = std::max(
        1,
        settings.bloom.downsampleFactor
    );

    const int blurWidth = std::max(
        1,
        width / factor
    );

    const int blurHeight = std::max(
        1,
        height / factor
    );

    // Release previous GPU resources
    releaseBloomTextures();

    // Full-resolution scene texture
    sceneTexture = LoadRenderTexture(
        width,
        height
    );

    // Downsampled bloom textures
    bloomTextureA = LoadRenderTexture(
        blurWidth,
        blurHeight
    );

    bloomTextureB = LoadRenderTexture(
        blurWidth,
        blurHeight
    );

    // Validate all render textures
    if (!IsRenderTextureValid(sceneTexture) ||
        !IsRenderTextureValid(bloomTextureA) ||
        !IsRenderTextureValid(bloomTextureB))
    {
        TraceLog(
            LOG_WARNING,
            "Failed to create bloom render textures"
        );

        releaseBloomTextures();

        return;
    }

    // Configure texture filtering
    SetTextureFilter(
        sceneTexture.texture,
        TEXTURE_FILTER_BILINEAR
    );

    SetTextureFilter(
        bloomTextureA.texture,
        TEXTURE_FILTER_BILINEAR
    );

    SetTextureFilter(
        bloomTextureB.texture,
        TEXTURE_FILTER_BILINEAR
    );

    // Save current render dimensions
    bloomWidth = width;
    bloomHeight = height;

    bloomTexturesReady = true;

    TraceLog(
        LOG_INFO,
        "Bloom textures created: Scene %dx%d | Blur %dx%d",
        width,
        height,
        blurWidth,
        blurHeight
    );
}

void GalaxyRenderer::releaseBackgroundCache()
{
    if (backgroundCacheReady)
    {
        UnloadRenderTexture(backgroundCache);
    }

    backgroundCache = {};

    backgroundCacheReady = false;

    cachedBackgroundWidth = 0;
    cachedBackgroundHeight = 0;
}

void GalaxyRenderer::rebuildBackgroundCache()
{
    if (!backgroundShaderReady ||
        !settings.background.enabled)
    {
        return;
    }

    const int width = GetRenderWidth();
    const int height = GetRenderHeight();

    // Avoid invalid texture dimensions
    if (width <= 0 || height <= 0)
    {
        return;
    }

    // Release previous GPU resources
    releaseBackgroundCache();

    // Create off-screen render texture
    backgroundCache = LoadRenderTexture(
        width,
        height
    );

    if (!IsRenderTextureValid(backgroundCache))
    {
        TraceLog(
            LOG_WARNING,
            "Failed to create background cache"
        );

        UnloadRenderTexture(backgroundCache);
        backgroundCache = {};

        return;
    }

    // Configure texture filtering
    SetTextureFilter(
        backgroundCache.texture,
        TEXTURE_FILTER_BILINEAR
    );

    const Vector2 resolution{
        static_cast<float>(width),
        static_cast<float>(height)
    };

    // Upload background resolution
    SetShaderValue(
        backgroundShader,
        backgroundResolutionLoc,
        &resolution,
        SHADER_UNIFORM_VEC2
    );

    // Render static background into texture
    BeginTextureMode(backgroundCache);

    ClearBackground(settings.backgroundColor);

    BeginShaderMode(backgroundShader);

    DrawRectangle(
        0,
        0,
        width,
        height,
        WHITE
    );

    EndShaderMode();

    EndTextureMode();

    // Update cache state
    cachedBackgroundWidth = width;
    cachedBackgroundHeight = height;

    backgroundCacheReady = true;

    TraceLog(
        LOG_INFO,
        "Background cache created: %d x %d",
        width,
        height
    );
}

void GalaxyRenderer::drawBackground()
{
    if (!backgroundShaderReady ||
        !settings.background.enabled)
    {
        return;
    }

    const int width = GetRenderWidth();
    const int height = GetRenderHeight();

    if (width <= 0 || height <= 0)
    {
        return;
    }

    // Draw cached background
    if (backgroundCacheReady &&
        cachedBackgroundWidth == width &&
        cachedBackgroundHeight == height)
    {
        Rectangle source{
            0.0f,
            0.0f,
            static_cast<float>(width),
            -static_cast<float>(height)
        };

        Rectangle destination{
            0.0f,
            0.0f,
            static_cast<float>(GetScreenWidth()),
            static_cast<float>(GetScreenHeight())
        };

        DrawTexturePro(
            backgroundCache.texture,
            source,
            destination,
            Vector2{0.0f, 0.0f},
            0.0f,
            WHITE
        );

        return;
    }

    // Fallback to real-time shader rendering
    const Vector2 resolution{
        static_cast<float>(width),
        static_cast<float>(height)
    };

    SetShaderValue(
        backgroundShader,
        backgroundResolutionLoc,
        &resolution,
        SHADER_UNIFORM_VEC2
    );

    BeginShaderMode(backgroundShader);

    DrawRectangle(
        0,
        0,
        GetScreenWidth(),
        GetScreenHeight(),
        WHITE
    );

    EndShaderMode();
}

void GalaxyRenderer::drawSunGlow()
{
    const auto& sun = settings.sun;

    if (!sun.enableGlow || sun.glowRadius <= 1.0f)
    {
        return;
    }

    const Vector3 sunPosition{0.0f, 0.0f, 0.0f};

    // Convert world position to screen position
    const Vector2 screenPosition =
        GetWorldToScreen(sunPosition, camera);

    // Calculate camera distance
    const float distance = Vector3Distance(
        camera.position,
        sunPosition
    );

    const float radius = settings.sunRadius;

    if (distance <= radius)
    {
        return;
    }

    // Calculate perspective projection
    const float halfFov =
        camera.fovy * DEG2RAD * 0.5f;

    const float focalLength =
        GetScreenHeight() * 0.5f
        / std::tan(halfFov);

    // Calculate projected sphere radius
    const float screenRadius =
        focalLength * radius
        / std::sqrt(
            distance * distance - radius * radius
        );

    const float glowRadius =
        screenRadius * sun.glowRadius;

    const float intensity =
        Clamp(sun.glowIntensity, 0.0f, 1.0f);

    const Color innerColor =
        ColorAlpha(sun.glowColor, intensity);

    const Color outerColor =
        ColorAlpha(sun.glowColor, 0.0f);

    // Additive glow
    BeginBlendMode(BLEND_ADDITIVE);

    DrawCircleGradient(
        screenPosition,
        glowRadius,
        innerColor,
        outerColor
    );

    EndBlendMode();
}

void GalaxyRenderer::processNetworkEvents(
    const NetworkFrame& frame)
{
    const auto& config = settings.particles;

    if (!config.enabled ||
        config.maxParticlesPerUpdate <= 0)
    {
        syncPlanets(frame);
        return;
    }

    const Vector3 center{0.0f, 0.0f, 0.0f};

    int generated = 0;

    // Removed network entries
    for (const auto& entry : frame.changes.removed)
    {
        if (generated >= config.maxParticlesPerUpdate)
        {
            break;
        }

        if (entry.processId == 0)
        {
            continue;
        }

        auto it = std::find_if(
            planets.begin(),
            planets.end(),
            [&entry](const Planet& planet)
            {
                return planet.pid == entry.processId;
            }
        );

        if (it != planets.end())
        {
            spawnParticle(
                it->position,
                center,
                config.removedColor
            );

            ++generated;
        }
    }

    // Synchronize planets with the latest snapshot
    syncPlanets(frame);

    // Added network entries
    for (const auto& entry : frame.changes.added)
    {
        if (generated >= config.maxParticlesPerUpdate)
        {
            break;
        }

        if (entry.processId == 0)
        {
            continue;
        }

        auto it = std::find_if(
            planets.begin(),
            planets.end(),
            [&entry](const Planet& planet)
            {
                return planet.pid == entry.processId;
            }
        );

        if (it != planets.end())
        {
            spawnParticle(
                center,
                it->position,
                config.addedColor
            );

            ++generated;
        }
    }
}

void GalaxyRenderer::spawnParticle(
    Vector3 start,
    Vector3 target,
    Color color)
{
    const auto& config = settings.particles;

    if (!config.enabled || config.maxParticles <= 0)
    {
        return;
    }

    if (particles.size() >=
        static_cast<std::size_t>(config.maxParticles))
    {
        return;
    }

    NetworkParticle particle{};

    particle.position = start;
    particle.target = target;
    particle.color = color;

    particle.speed = config.speed;
    particle.radius = config.radius;
    particle.remainingLife = config.lifetime;

    particles.push_back(particle);
}

void GalaxyRenderer::updateParticles(float deltaTime)
{
    if (!settings.particles.enabled)
    {
        particles.clear();
        return;
    }

    for (auto& particle : particles)
    {
        particle.remainingLife -= deltaTime;

        const float distance = Vector3Distance(
            particle.position,
            particle.target
        );

        const float step = particle.speed * deltaTime;

        if (distance <= step)
        {
            particle.remainingLife = 0.0f;
            continue;
        }

        particle.position = Vector3MoveTowards(
            particle.position,
            particle.target,
            step
        );
    }

    std::erase_if(
        particles,
        [](const NetworkParticle& particle)
        {
            return particle.remainingLife <= 0.0f;
        }
    );
}

void GalaxyRenderer::drawParticles()
{
    if (!settings.particles.enabled)
    {
        return;
    }

    for (const auto& particle : particles)
    {
        DrawSphereEx(
            particle.position,
            particle.radius,
            4,
            6,
            particle.color
        );
    }
}

void GalaxyRenderer::drawPlanets()
{
    if (planetLightingReady)
    {
        // Update camera position once per frame
        SetShaderValue(
            planetShader,
            viewPositionLoc,
            &camera.position,
            SHADER_UNIFORM_VEC3
        );
    }

    for (const auto& planet : planets)
    {
        if (planetLightingReady)
        {
            // Upload planet type
            const int type = static_cast<int>(planet.type);

            SetShaderValue(
                planetShader,
                planetTypeLoc,
                &type,
                SHADER_UNIFORM_INT
            );

            // Upload procedural texture seed
            SetShaderValue(
                planetShader,
                textureSeedLoc,
                &planet.textureSeed,
                SHADER_UNIFORM_FLOAT
            );

            // Upload self-rotation angle
            SetShaderValue(
                planetShader,
                rotationAngleLoc,
                &planet.rotationAngle,
                SHADER_UNIFORM_FLOAT
            );

            // Render planet
            DrawModel(
                planetModel,
                planet.position,
                planet.radius,
                planet.color
            );
        }
        else
        {
            // Fallback rendering
            DrawSphere(
                planet.position,
                planet.radius,
                planet.color
            );
        }
    }
}

void GalaxyRenderer::drawPlanetRings()
{
    if (!settings.rings.enabled)
    {
        return;
    }

    const int segments = std::max(
        12,
        settings.rings.segments
    );

    const float angleStep =
        2.0f * PI / static_cast<float>(segments);

    for (const auto& planet : planets)
    {
        if (!planet.ring.has_value())
        {
            continue;
        }

        const auto& ring = planet.ring.value();

        // Calculate actual ring dimensions
        const float innerRadius =
            planet.radius * ring.innerRadiusRatio;

        const float outerRadius =
            planet.radius * ring.outerRadiusRatio;

        // Convert degrees to radians
        const float tilt = ring.tilt * DEG2RAD;
        const float rotation = ring.rotation * DEG2RAD;

        // Construct local ring coordinate system
        Vector3 axisX = {
            std::cos(rotation),
            0.0f,
            std::sin(rotation)
        };

        Vector3 axisZ = {
            -std::sin(rotation) * std::cos(tilt),
            std::sin(tilt),
            std::cos(rotation) * std::cos(tilt)
        };

        // Ensure the ring faces the camera
        Vector3 normal = Vector3CrossProduct(
            axisX,
            axisZ
        );

        Vector3 viewDirection = Vector3Subtract(
            camera.position,
            planet.position
        );

        if (Vector3DotProduct(normal, viewDirection) < 0.0f)
        {
            axisZ = Vector3Scale(axisZ, -1.0f);
        }

        // Calculate a point on the ring
        auto getRingPoint = [&](float angle, float radius)
        {
            Vector3 xOffset = Vector3Scale(
                axisX,
                std::cos(angle) * radius
            );

            Vector3 zOffset = Vector3Scale(
                axisZ,
                std::sin(angle) * radius
            );

            return Vector3Add(
                planet.position,
                Vector3Add(xOffset, zOffset)
            );
        };

        // Build the ring using triangles
        // Ring band configuration
struct RingBand
{
    float start;
    float end;
    float opacity;
    float brightness;
};

static constexpr std::array<RingBand, 7> bands = {{
    {0.00f, 0.10f, 0.30f, 0.75f},
    {0.12f, 0.25f, 0.65f, 0.90f},
    {0.26f, 0.43f, 0.90f, 1.00f},
    {0.44f, 0.55f, 0.70f, 0.85f},
    {0.62f, 0.78f, 0.85f, 1.10f},
    {0.80f, 0.92f, 0.55f, 0.95f},
    {0.95f, 1.00f, 0.25f, 0.80f}
}};

const float ringWidth = outerRadius - innerRadius;

// Render individual ring bands
for (const auto& band : bands)
{
    const float bandInner =
        innerRadius + ringWidth * band.start;

    const float bandOuter =
        innerRadius + ringWidth * band.end;

    // Adjust band brightness
    Color bandColor = {
        static_cast<unsigned char>(
            std::min(255.0f, ring.color.r * band.brightness)
        ),
        static_cast<unsigned char>(
            std::min(255.0f, ring.color.g * band.brightness)
        ),
        static_cast<unsigned char>(
            std::min(255.0f, ring.color.b * band.brightness)
        ),
        255
    };

    // Adjust band transparency
    bandColor = Fade(
        bandColor,
        ring.opacity * band.opacity
    );

    for (int i = 0; i < segments; ++i)
    {
        const float angle1 = i * angleStep;
        const float angle2 = (i + 1) * angleStep;

        Vector3 inner1 = getRingPoint(
            angle1,
            bandInner
        );

        Vector3 outer1 = getRingPoint(
            angle1,
            bandOuter
        );

        Vector3 inner2 = getRingPoint(
            angle2,
            bandInner
        );

        Vector3 outer2 = getRingPoint(
            angle2,
            bandOuter
        );

        DrawTriangle3D(
            inner1,
            outer1,
            outer2,
            bandColor
        );

        DrawTriangle3D(
            inner1,
            outer2,
            inner2,
            bandColor
        );
    }
}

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
                {
                    "Process ID",
                    std::to_string(planet.pid)
                },
                {
                    "Network Entries",
                    std::to_string(planet.connectionCount)
                },
                {
                    "TCP",
                    std::to_string(planet.tcpCount)
                },
                {
                    "UDP",
                    std::to_string(planet.udpCount)
                },
                {
                    "IPv4",
                    std::to_string(planet.ipv4Count)
                },
                {
                    "IPv6",
                    std::to_string(planet.ipv6Count)
                }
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
                "Network Entries",
                std::to_string(overview.totalConnections)
            },
            {
                "TCP",
                std::to_string(overview.tcpCount)
            },
            {
                "UDP",
                std::to_string(overview.udpCount)
            },
            {
                "IPv4",
                std::to_string(overview.ipv4Count)
            },
            {
                "IPv6",
                std::to_string(overview.ipv6Count)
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
                "Other TCP",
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

void GalaxyRenderer::syncPlanets(const NetworkFrame& frame)
{
    std::erase_if(planets, [&frame](const Planet& planet)
    {
        return !frame.processes.contains(planet.pid);
    });

    for (auto& planet : planets)
    {
        auto it = frame.processes.find(planet.pid);

        if (it == frame.processes.end())
        {
            continue;
        }

        const auto& process = it->second;

        updatePlanetData(planet, process);
    }

    addMissingPlanets(frame);
}
