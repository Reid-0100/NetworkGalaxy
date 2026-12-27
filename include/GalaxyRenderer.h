#pragma once

#include <raylib.h>
#include "GalaxySettings.h"

#include <vector>


struct Star
{
    Vector3 position;
    Color color;
    float size;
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
};