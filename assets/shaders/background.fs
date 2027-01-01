#version 330

uniform vec2 resolution;

// Background settings
uniform vec3 topColor;
uniform vec3 middleColor;
uniform vec3 bottomColor;

uniform float gradientStrength;
uniform float vignetteStrength;

out vec4 finalColor;

// Generate pseudo-random values
float hash2D(vec2 p)
{
    vec3 q = fract(
        p.xyx * vec3(0.1031, 0.1030, 0.0973)
    );

    q += dot(q, q.yzx + 33.33);

    return fract((q.x + q.y) * q.z);
}

// Smooth 2D value noise
float cloudNoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = mix(
        hash2D(i),
        hash2D(i + vec2(1, 0)),
        f.x
    );

    float b = mix(
        hash2D(i + vec2(0, 1)),
        hash2D(i + vec2(1, 1)),
        f.x
    );

    return mix(a, b, f.y);
}

// Fractal Brownian Motion
float cloudFbm(vec2 p)
{
    float sum = 0.0;
    float weight = 0.5;

    for (int i = 0; i < 4; ++i)
    {
        sum += weight * cloudNoise(p);

        p = mat2(
            1.6, 1.2,
            -1.2, 1.6
        ) * p + vec2(7.3, 13.1);

        weight *= 0.5;
    }

    return sum / 0.9375;
}

void main()
{
    // Normalized screen coordinates
    vec2 uv = gl_FragCoord.xy / resolution;

    // Vertical color gradient
    vec3 color = mix(
        bottomColor,
        middleColor,
        smoothstep(0.0, 0.60, uv.y)
    );

    color = mix(
        color,
        topColor,
        smoothstep(0.50, 1.0, uv.y)
    );

    // Subtle directional color variation
    vec2 offset = uv - vec2(0.85, 0.10);

    float distanceToRegion = length(offset);

    float region = 1.0 - smoothstep(
        0.0,
        0.85,
        distanceToRegion
    );

    color = mix(
        color,
        bottomColor,
        region * gradientStrength
    );

    // Procedural deep-space nebula
    if (region > 0.0)
    {
        // Correct screen aspect ratio
        vec2 p = offset * vec2(
            resolution.x / resolution.y,
            1.0
        );

        // Create diagonal cloud structures
        vec2 q = vec2(
            p.x - 0.85 * p.y,
            p.y
        );

        // Domain warping
        float warp = cloudNoise(
            p * 3.0 + vec2(4.2, 1.7)
        ) - 0.5;

        q.x += 0.28 * warp;

        // Generate layered nebula density
        float n = cloudFbm(
            q * vec2(8.0, 3.0)
            + vec2(12.7, 5.2)
        );

        float density = smoothstep(
            0.28,
            0.76,
            n
        );

        // Blend nebula with existing background
        color +=
            region
            * gradientStrength
            * density
            * bottomColor
            * 1.6;
        // Fine cosmic dust structures
    float dustNoise = cloudFbm(
        q * vec2(32.0, 8.0)
        + vec2(23.7, 11.5)
    );

    // Create thin irregular dust filaments
    float filament = abs(
        dustNoise - 0.5
    );

    float dustMask = 1.0 - smoothstep(
        0.005,
        0.045,
        filament
    );

    // Restrict dust to nebula regions
    float dustRegion =
        region
        * smoothstep(0.30, 0.70, density);

    // Subtle warm interstellar dust
    vec3 dustColor = vec3(
        0.085,
        0.048,
        0.025
    );

    // Dark absorption clouds
    float absorption = smoothstep(
        0.52,
        0.78,
        dustNoise
    );

    color *= 1.0 - absorption * dustRegion * 0.35;

    // Add illuminated dust filaments
    color +=
        dustColor
        * dustMask
        * dustRegion
        * 0.55;
    }

    // Vignette effect
    vec2 centered = uv - vec2(0.5);

    float vignette = smoothstep(
        0.25,
        0.75,
        length(centered)
    );

    color *= 1.0 - vignette * vignetteStrength;

    finalColor = vec4(color, 1.0);
}