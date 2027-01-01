#version 330

// Input texture coordinates
in vec2 fragTexCoord;

// Input bloom texture
uniform sampler2D texture0;

// Horizontal or vertical blur direction
uniform vec2 direction;

// Output color
out vec4 finalColor;

// Gaussian kernel weights
const float weights[5] = float[](
    0.2270270270,
    0.1945945946,
    0.1216216216,
    0.0540540541,
    0.0162162162
);

void main()
{
    // Calculate the size of one texture pixel
    vec2 texelSize = 1.0 / vec2(
        textureSize(texture0, 0)
    );

    // Calculate sampling direction
    vec2 offset = direction * texelSize;

    // Prevent sampling across texture boundaries
    vec2 minUV = texelSize * 0.5;
    vec2 maxUV = vec2(1.0) - minUV;

    // Sample center pixel
    vec3 result = texture(
        texture0,
        fragTexCoord
    ).rgb * weights[0];

    // Sample neighboring pixels
    for (int i = 1; i < 5; ++i)
    {
        vec2 sampleOffset = offset * float(i);

        vec2 positiveUV = clamp(
            fragTexCoord + sampleOffset,
            minUV,
            maxUV
        );

        vec2 negativeUV = clamp(
            fragTexCoord - sampleOffset,
            minUV,
            maxUV
        );

        result += texture(
            texture0,
            positiveUV
        ).rgb * weights[i];

        result += texture(
            texture0,
            negativeUV
        ).rgb * weights[i];
    }

    // Final blurred color
    finalColor = vec4(result, 1.0);
}