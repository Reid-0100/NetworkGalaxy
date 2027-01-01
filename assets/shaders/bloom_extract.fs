#version 330

// Input from default raylib vertex shader
in vec2 fragTexCoord;

// Original scene texture
uniform sampler2D texture0;

// Bloom brightness threshold
uniform float threshold;

// Output color
out vec4 finalColor;

void main()
{
    // Sample original scene
    vec3 sceneColor = texture(
        texture0,
        fragTexCoord
    ).rgb;

    // Calculate perceived brightness
    float brightness = dot(
        sceneColor,
        vec3(0.2126, 0.7152, 0.0722)
    );

    // Soft threshold transition
    float bloomMask = smoothstep(
        threshold - 0.10,
        threshold + 0.10,
        brightness
    );

    // Extract bright regions
    vec3 brightColor = sceneColor * bloomMask;

    finalColor = vec4(
        brightColor,
        1.0
    );
}