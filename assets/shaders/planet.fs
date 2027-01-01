#version 330

// Inputs from vertex shader
in vec3 fragPosition;
in vec3 fragNormal;
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 localPosition;

// Material color
uniform vec4 colDiffuse;

// Planet material properties
uniform int planetType;
uniform float textureSeed;
uniform float rotationAngle;

// Light and camera positions
uniform vec3 lightPosition;
uniform vec3 viewPosition;

// Lighting settings
uniform vec3 lightColor;
uniform float ambientStrength;
uniform float diffuseStrength;
uniform float specularStrength;
uniform float shininess;
uniform float rimStrength;
uniform float rimPower;

// Final output
out vec4 finalColor;

// Pseudo-random value for a 3D grid point
float hash3D(vec3 p)
{
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);

    return fract((p.x + p.y) * p.z);
}

// Smooth 3D value noise
float noise3D(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);

    // Smooth interpolation
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash3D(i + vec3(0, 0, 0));
    float n100 = hash3D(i + vec3(1, 0, 0));
    float n010 = hash3D(i + vec3(0, 1, 0));
    float n110 = hash3D(i + vec3(1, 1, 0));

    float n001 = hash3D(i + vec3(0, 0, 1));
    float n101 = hash3D(i + vec3(1, 0, 1));
    float n011 = hash3D(i + vec3(0, 1, 1));
    float n111 = hash3D(i + vec3(1, 1, 1));

    float lower = mix(
        mix(n000, n100, f.x),
        mix(n010, n110, f.x),
        f.y
    );

    float upper = mix(
        mix(n001, n101, f.x),
        mix(n011, n111, f.x),
        f.y
    );

    return mix(lower, upper, f.z);
}

// Fractal Brownian Motion
float fbm(vec3 p)
{
    float value = 0.0;
    float amplitude = 0.5;

    for (int i = 0; i < 4; ++i)
    {
        value += amplitude * noise3D(p);

        p = p * 2.03 + vec3(13.1, 7.7, 19.3);

        amplitude *= 0.5;
    }

    return value / 0.9375;
}

// Rotate procedural texture coordinates around Y axis
vec3 rotateY(vec3 position, float angle)
{
    float c = cos(angle);
    float s = sin(angle);

    return vec3(
        position.x * c - position.z * s,
        position.y,
        position.x * s + position.z * c
    );
}

vec3 rockyMaterial(vec3 p, vec3 color, vec3 seed)
{
    float terrain = fbm(p * 4.0 + seed);
    float detail = fbm(p * 16.0 + seed);

    float mask = smoothstep(
        0.25, 0.75,
        terrain * 0.75 + detail * 0.25
    );

    return mix(
        color * 0.50,
        color * 1.35,
        mask
    );
}

vec3 desertMaterial(vec3 p, vec3 color, vec3 seed)
{
    float terrain = fbm(p * 3.0 + seed);

    float dunes = sin(
        p.y * 28.0 + terrain * 12.0
    ) * 0.5 + 0.5;

    vec3 sand = mix(
        color * vec3(0.75, 0.55, 0.40),
        color * vec3(1.30, 1.20, 1.05),
        terrain
    );

    return sand * (0.88 + dunes * 0.20);
}

vec3 iceMaterial(vec3 p, vec3 color, vec3 seed)
{
    float ice = fbm(p * 5.0 + seed);

    float fractures = abs(
        fbm(p * 9.0 + seed) - 0.5
    );

    float cracks = 1.0 - smoothstep(
        0.01, 0.045, fractures
    );

    vec3 surface = mix(
        color * 0.70,
        vec3(0.90, 0.95, 1.0),
        ice
    );

    return surface * (1.0 - cracks * 0.45);
}

vec3 oceanMaterial(vec3 p, vec3 color, vec3 seed)
{
    float terrain = fbm(p * 2.8 + seed);

    float landMask = smoothstep(
        0.49, 0.55, terrain
    );

    vec3 ocean = mix(
        vec3(0.025, 0.10, 0.26),
        color,
        terrain
    );

    vec3 land = mix(
        vec3(0.12, 0.28, 0.12),
        vec3(0.55, 0.47, 0.27),
        smoothstep(0.52, 0.75, terrain)
    );

    vec3 surface = mix(ocean, land, landMask);

    float clouds = fbm(
        p * 5.5 + seed + vec3(17.0)
    );

    float cloudMask = smoothstep(
        0.56, 0.72, clouds
    );

    return mix(
        surface,
        vec3(0.95, 0.97, 1.0),
        cloudMask * 0.80
    );
}

vec3 gasGiantMaterial(vec3 p, vec3 color, vec3 seed)
{
    float turbulence = fbm(p * 3.0 + seed);

    float bands = sin(
        p.y * 32.0 + turbulence * 5.0
    ) * 0.5 + 0.5;

    float fineBands = sin(
        p.y * 85.0 + turbulence * 8.0
    ) * 0.5 + 0.5;

    vec3 darkBand =
        color * vec3(0.65, 0.48, 0.35);

    vec3 lightBand =
        color * vec3(1.20, 1.12, 1.05);

    vec3 surface = mix(
        darkBand,
        lightBand,
        bands
    );

    return surface * (0.90 + fineBands * 0.15);
}

vec3 volcanicMaterial(vec3 p, vec3 color, vec3 seed)
{
    float terrain = fbm(p * 6.0 + seed);

    float fissures = abs(
        fbm(p * 4.0 + seed) - 0.5
    );

    float lavaMask = 1.0 - smoothstep(
        0.008, 0.045, fissures
    );

    vec3 rock = color * (0.15 + terrain * 0.35);

    vec3 lava = mix(
        vec3(0.85, 0.08, 0.01),
        vec3(1.0, 0.65, 0.05),
        terrain
    );

    return mix(rock, lava, lavaMask);
}

vec3 iceGiantMaterial(vec3 p, vec3 color, vec3 seed)
{
    float turbulence = fbm(p * 2.5 + seed);

    float bands = sin(
        p.y * 18.0 + turbulence * 3.0
    ) * 0.5 + 0.5;

    vec3 deepColor =
        color * vec3(0.35, 0.70, 0.95);

    vec3 brightColor =
        color * vec3(0.90, 1.20, 1.30);

    return mix(
        deepColor,
        brightColor,
        bands * 0.35 + turbulence * 0.65
    );
}

vec3 metallicMaterial(vec3 p, vec3 color, vec3 seed)
{
    float minerals = fbm(p * 7.0 + seed);

    float veins = abs(
        fbm(p * 12.0 + seed) - 0.5
    );

    float veinMask = 1.0 - smoothstep(
        0.01, 0.055, veins
    );

    vec3 metal = mix(
        color * 0.45,
        color * 1.25,
        minerals
    );

    return mix(
        metal,
        vec3(0.85, 0.88, 0.92),
        veinMask * 0.60
    );
}

void main()
{
    vec3 normal = normalize(fragNormal);

    vec3 lightDir = normalize(
        lightPosition - fragPosition
    );

    vec3 viewDir = normalize(
        viewPosition - fragPosition
    );

    // Normalized planet surface coordinates
    vec3 surfacePosition = normalize(localPosition);

    // Apply planet self-rotation
    surfacePosition = rotateY(
        surfacePosition,
        rotationAngle
    );

    // Generate independent texture offset
    vec3 seedOffset = vec3(
        textureSeed * 0.137,
        textureSeed * 0.271,
        textureSeed * 0.419
    );

    // Original planet color
    vec3 planetColor = colDiffuse.rgb * fragColor.rgb;

    // Select procedural planet material
    vec3 baseColor;

    switch (planetType)
    {
        case 0: // Rocky
            baseColor = rockyMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 1: // Desert
            baseColor = desertMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 2: // Ice
            baseColor = iceMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 3: // Ocean
            baseColor = oceanMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 4: // Gas Giant
            baseColor = gasGiantMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 5: // Volcanic
            baseColor = volcanicMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 6: // Ice Giant
            baseColor = iceGiantMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        case 7: // Metallic
            baseColor = metallicMaterial(
                surfacePosition, planetColor, seedOffset
            );
            break;

        default:
            baseColor = planetColor;
            break;
    }
    // Preserve procedural surface details
    float luminance = dot(
        baseColor,
        vec3(0.2126, 0.7152, 0.0722)
    );

    // Calculate original palette brightness
    float paletteLuminance = max(
        dot(
            planetColor,
            vec3(0.2126, 0.7152, 0.0722)
        ),
        0.05
    );

    // Preserve texture contrast
    float textureIntensity = clamp(
        luminance / paletteLuminance,
        0.25,
        1.65
    );

    // Apply assigned palette color
    vec3 tintedSurface =
        planetColor * textureIntensity;

    // Material-specific color influence
    float colorInfluence = 0.75;

    switch (planetType)
    {
        case 0: // Rocky
            colorInfluence = 0.80;
            break;

        case 1: // Desert
            colorInfluence = 0.75;
            break;

        case 2: // Ice
            colorInfluence = 0.85;
            break;

        case 3: // Ocean
            colorInfluence = 0.60;
            break;

        case 4: // Gas Giant
            colorInfluence = 0.80;
            break;

        case 5: // Volcanic
            colorInfluence = 0.65;
            break;

        case 6: // Ice Giant
            colorInfluence = 0.85;
            break;

        case 7: // Metallic
            colorInfluence = 0.85;
            break;
    }

    // Combine material details and assigned color
    baseColor = mix(
        baseColor,
        tintedSurface,
        colorInfluence
    );

    // Ambient lighting
    vec3 ambient =
        ambientStrength * baseColor;

    // Diffuse lighting
    float diffuseFactor = max(
        dot(normal, lightDir),
        0.0
    );

    vec3 diffuse =
        diffuseStrength
        * diffuseFactor
        * lightColor
        * baseColor;

    // Blinn-Phong specular lighting
    vec3 halfwayDir = normalize(
        lightDir + viewDir
    );

    float specularFactor = pow(
        max(dot(normal, halfwayDir), 0.0),
        shininess
    );

    vec3 specular =
        specularStrength
        * specularFactor
        * lightColor
        * diffuseFactor;

    // Fresnel atmospheric lighting
    float fresnel = 1.0 - clamp(
        dot(normal, viewDir),
        0.0,
        1.0
    );

    // Default atmosphere properties
    vec3 atmosphereColor = planetColor;
    float atmosphereStrength = 1.0;
    float atmospherePower = rimPower;

    // Material-specific atmosphere
    switch (planetType)
    {
        case 0: // Rocky
            atmosphereStrength = 0.65;
            atmospherePower = 4.0;
            break;

        case 1: // Desert
            atmosphereColor = mix(
                planetColor,
                vec3(1.0, 0.72, 0.40),
                0.35
            );
            atmosphereStrength = 1.10;
            atmospherePower = 3.0;
            break;

        case 2: // Ice
            atmosphereColor = mix(
                planetColor,
                vec3(0.65, 0.85, 1.0),
                0.45
            );
            atmosphereStrength = 1.40;
            atmospherePower = 3.0;
            break;

        case 3: // Ocean
            atmosphereColor = mix(
                planetColor,
                vec3(0.30, 0.65, 1.0),
                0.50
            );
            atmosphereStrength = 1.80;
            atmospherePower = 3.5;
            break;

        case 4: // Gas Giant
            atmosphereStrength = 1.25;
            atmospherePower = 2.5;
            break;

        case 5: // Volcanic
            atmosphereColor = mix(
                planetColor,
                vec3(1.0, 0.25, 0.06),
                0.40
            );
            atmosphereStrength = 1.15;
            atmospherePower = 3.5;
            break;

        case 6: // Ice Giant
            atmosphereColor = mix(
                planetColor,
                vec3(0.40, 0.85, 1.0),
                0.35
            );
            atmosphereStrength = 1.65;
            atmospherePower = 2.8;
            break;

        case 7: // Metallic
            atmosphereStrength = 0.55;
            atmospherePower = 4.5;
            break;
    }

    // Atmospheric scattering approximation
    float atmosphere = pow(
        fresnel,
        atmospherePower * 0.55
    );

    // Stronger atmosphere on the illuminated side
    float sunInfluence = 0.55 + 0.45 * max(
        dot(normal, lightDir),
        0.0
    );

    // Final atmospheric rim
    vec3 rim =
        atmosphereColor
        * atmosphere
        * atmosphereStrength
        * rimStrength
        * sunInfluence;

    // Combine lighting components
    vec3 result = ambient + diffuse + specular + rim;

    finalColor = vec4(
        result,
        colDiffuse.a * fragColor.a
    );
}