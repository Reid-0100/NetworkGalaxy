#pragma once

#include <raylib.h>
#include "GalaxySettings.h"

#include <vector>
#include <cstdint>
#include <cstddef>
#include <string>
#include <optional>

#include "UITheme.h"

struct Star
{
    Vector3 position;
    Color color;
    float size;
};

struct Planet
{
    std::uint32_t pid{};
    std::string processName;
    std::size_t connectionCount{};

    Vector3 position{};
    float radius{};
    float orbitRadius{};
    float orbitAngle{};
    float orbitSpeed{};

    Color color{};
};

struct NetworkOverview
{
    std::size_t processCount{};
    std::size_t totalConnections{};

    std::size_t listening{};
    std::size_t connecting{};
    std::size_t established{};
    std::size_t closing{};
    std::size_t other{};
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

    void initializeCamera();
    void update();
    void draw();
    std::vector<Star> stars;

    void generateStars();
    void drawStars();
    void drawOrbits();

    std::vector<Planet> planets;

    void generatePlanets();
    void updatePlanets(float deltaTime);
    void drawPlanets();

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

