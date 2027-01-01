#pragma once

#include <raylib.h>
#include "GalaxySettings.h"

#include <vector>
#include <cstdint>
#include <cstddef>
#include <string>
#include <optional>

#include "UITheme.h"

#include "NetworkFrame.h"

#include "NetworkWorker.h"

struct Star
{
    Vector3 position;
    Color color;
    float size;
};

struct NetworkParticle
{
    Vector3 position{};
    Vector3 target{};

    Color color{};

    float speed{};
    float radius{};
    float remainingLife{};
};

enum class PlanetType : int
{
    Rocky = 0,
    Desert,
    Ice,
    Ocean,
    GasGiant,
    Volcanic,
    IceGiant,
    Metallic,

    Count
};

struct PlanetRing
{
    // Ring dimensions
    float innerRadiusRatio{};
    float outerRadiusRatio{};

    // Orientation in degrees
    float tilt{};
    float rotation{};

    // Ring appearance
    Color color{};
    float opacity{};
};

struct Planet
{
    std::uint32_t pid{};
    std::string processName;
    std::size_t connectionCount{};
    std::size_t tcpCount{};
    std::size_t udpCount{};
    std::size_t ipv4Count{};
    std::size_t ipv6Count{};

    Vector3 position{};
    float radius{};
    float orbitRadius{};
    float orbitAngle{};
    float orbitSpeed{};

    Color color{};

    PlanetType type = PlanetType::Rocky;

    // Assigned palette index
    std::optional<std::size_t> colorIndex;

    float textureSeed = 0.0f;

    // Planet self-rotation
    float rotationAngle = 0.0f;
    float rotationSpeed = 0.0f;
    // Optional planetary ring
    std::optional<PlanetRing> ring;
};



struct InfoRow
{
    std::string label;
    std::string value;
    std::optional<Color> valueColor{};
};

class GalaxyRenderer {
public:
    explicit GalaxyRenderer(GalaxySettings initialSettings = {});
    ~GalaxyRenderer();

    void run();

private:
    GalaxySettings settings{};
    Camera3D camera{};

    // GPU rendering resources
    Shader planetShader{};
    Model planetModel{};

    bool planetLightingReady = false;

    // Shader uniform locations
    int viewPositionLoc = -1;

    // Planet material uniform locations
    int planetTypeLoc = -1;
    int textureSeedLoc = -1;
    int rotationAngleLoc = -1;

    // Lighting initialization
    void initializePlanetLighting();
    // Sun shader resources
    Shader sunShader{};

    bool sunShaderReady = false;

    int sunViewPositionLoc = -1;
    int sunTimeLoc = -1;

    // Sun rendering
    void initializeSunShader();
    void drawSun();
    void drawSunGlow();

    // Background shader resources
    Shader backgroundShader{};

    bool backgroundShaderReady = false;

    int backgroundResolutionLoc = -1;

    // Static background cache
    RenderTexture2D backgroundCache{};

    bool backgroundCacheReady = false;

    int cachedBackgroundWidth = 0;
    int cachedBackgroundHeight = 0;

    // Background cache management
    void rebuildBackgroundCache();
    void releaseBackgroundCache();

    // Bloom shader resources
    Shader bloomExtractShader{};
    Shader bloomBlurShader{};
    Shader bloomCombineShader{};

    // Bloom render textures
    RenderTexture2D sceneTexture{};
    RenderTexture2D bloomTextureA{};
    RenderTexture2D bloomTextureB{};

    // Resource status
    bool bloomShadersReady = false;
    bool bloomTexturesReady = false;

    // Cached render dimensions
    int bloomWidth = 0;
    int bloomHeight = 0;

    // Shader uniform locations
    int bloomThresholdLoc = -1;
    int bloomDirectionLoc = -1;
    int bloomIntensityLoc = -1;
    int bloomTextureLoc = -1;

    // Bloom resource management
    void initializeBloomShaders();
    void rebuildBloomTextures();
    void releaseBloomTextures();
    void releaseBloomShaders();

    // Bloom rendering
    void applyBloom();

    // Background rendering
    void initializeBackgroundShader();
    void drawBackground();

    NetworkWorker networkWorker;

    std::uint64_t lastFrameId = 0;

    void initializeCamera();
    void update();
    void draw();
    std::vector<Star> stars;

    void generateStars();
    void drawStars();
    void drawOrbits();

    std::vector<Planet> planets;

    // Network particle system
    std::vector<NetworkParticle> particles;

    void spawnParticle(
        Vector3 start,
        Vector3 target,
        Color color
    );

    void updateParticles(float deltaTime);

    void drawParticles();

    void processNetworkEvents(
        const NetworkFrame& frame
    );

    void generatePlanets(const NetworkFrame& frame);
    void initializePlanetMaterial(Planet& planet) const;
    void initializePlanetRing(Planet& planet) const;
    void syncPlanets(const NetworkFrame& frame);

    void updatePlanetData(
        Planet& planet,
        const ProcessInfo& process
    );

    void addMissingPlanets(const NetworkFrame& frame);
    void updatePlanets(float deltaTime);
    void drawPlanets();
    void drawPlanetRings();

    std::optional<std::uint32_t> hoveredPid;

    NetworkOverview overview{};

    bool hoveredSun = false;

    void drawNetworkOverview();

    void handlePlanetHover();
    void drawTooltip();

    Font regularFont{};
    Font boldFont{};

    UITheme theme{};

    void drawInfoCard(
        const std::string& title,
        Color accentColor,
        const std::vector<InfoRow>& rows
    );

    Font loadFontWithFallback(const std::string& filename);

};

