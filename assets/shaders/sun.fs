#version 330

in vec3 fragPosition;
in vec3 fragNormal;

// Camera position
uniform vec3 viewPosition;

// Sun appearance
uniform vec3 coreColor;
uniform vec3 surfaceColor;
uniform vec3 edgeColor;

uniform float intensity;
uniform float time;

// Final output
out vec4 finalColor;

// Generate pseudo-random values
float hashCell(vec3 p)
{
    p = fract(
        p * vec3(0.1031, 0.1030, 0.0973)
    );

    p += dot(p, p.yzx + 33.33);

    return fract((p.x + p.y) * p.z);
}

// Smooth 3D value noise
float noise3D(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = mix(
        hashCell(i),
        hashCell(i + vec3(1, 0, 0)),
        f.x
    );

    float b = mix(
        hashCell(i + vec3(0, 1, 0)),
        hashCell(i + vec3(1, 1, 0)),
        f.x
    );

    float c = mix(
        hashCell(i + vec3(0, 0, 1)),
        hashCell(i + vec3(1, 0, 1)),
        f.x
    );

    float d = mix(
        hashCell(i + vec3(0, 1, 1)),
        hashCell(i + vec3(1, 1, 1)),
        f.x
    );

    return mix(
        mix(a, b, f.y),
        mix(c, d, f.y),
        f.z
    );
}

// Fractal plasma surface
float plasma(vec3 p)
{
    float sum = 0.0;
    float weight = 0.5;

    for (int i = 0; i < 5; ++i)
    {
        // Reduce aliasing at smaller screen sizes
        float resolved = 1.0 - smoothstep(
            0.45,
            1.3,
            length(fwidth(p))
        );

        sum += weight * mix(
            0.5,
            noise3D(p),
            resolved
        );

        p = p.yzx * 2.07
            + vec3(8.1, 11.7, 4.3);

        weight *= 0.5;
    }

    return sum / 0.96875;
}

void main()
{
    // Surface normal
    vec3 n = normalize(fragNormal);

    // Camera direction
    vec3 v = normalize(
        viewPosition - fragPosition
    );

    float facing = clamp(
        dot(n, v),
        0.0,
        1.0
    );

    // Slow plasma movement
    vec3 drift = vec3(
        0.039,
        -0.025,
        0.017
    ) * time;

    // Distort the surface coordinates
    float warp = noise3D(
        n * 2.6 - drift
    ) - 0.5;

    // Generate solar plasma
    float cloud = plasma(
        n * 4.1
        + drift
        + warp * vec3(1.2, -0.7, 1.5)
    );

    // Generate temperature variation
    float heat = smoothstep(
        0.27,
        0.74,
        cloud
    );

    // Warm golden regions
    vec3 warm = mix(
        surfaceColor,
        edgeColor,
        0.18
    );

    // Soft creamy white regions
    vec3 cream = mix(
        surfaceColor,
        coreColor,
        0.90
    );

    // Blend temperature regions
    vec3 color = mix(
        warm,
        cream,
        0.16 + 0.78 * heat
    );

    // Gentle solar limb darkening
    float limb = pow(
        1.0 - facing,
        1.6
    );

    color = mix(
        color,
        edgeColor,
        0.20 * limb
    );

    // Calibrated emission intensity
    float gain = max(
        intensity,
        0.0
    ) / 1.10;

    // Preserve surface details
    float light =
        (0.886 + 0.092 * heat)
        * (1.0 - 0.055 * limb);

    // Final solar surface
    finalColor = vec4(
        color * light * gain,
        1.0
    );
}