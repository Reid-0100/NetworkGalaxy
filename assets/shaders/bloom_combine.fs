#version 330

// Input texture coordinates
in vec2 fragTexCoord;

// Original scene texture
uniform sampler2D texture0;

// Blurred bloom texture
uniform sampler2D bloomTexture;

// Bloom intensity
uniform float intensity;

// Final output
out vec4 finalColor;

void main()
{
    // Sample original scene
    vec4 sceneColor = texture(
        texture0,
        fragTexCoord
    );

    // Sample blurred highlights
    vec3 bloomColor = texture(
        bloomTexture,
        fragTexCoord
    ).rgb;

    // Apply configurable bloom intensity
    bloomColor *= intensity;

    // Screen blending
    vec3 result = sceneColor.rgb
        + bloomColor * (1.0 - sceneColor.rgb);

    // Keep output within LDR color range
    result = clamp(
        result,
        vec3(0.0),
        vec3(1.0)
    );

    // Preserve original alpha
    finalColor = vec4(
        result,
        sceneColor.a
    );
}