#version 330

// Vertex inputs
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
in vec4 vertexColor;

// Transformation matrices
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;

// Outputs to fragment shader
out vec3 fragPosition;
out vec3 fragNormal;
out vec2 fragTexCoord;
out vec4 fragColor;

// Object-space position for procedural textures
out vec3 localPosition;

void main()
{
    // Preserve object-space coordinates
    localPosition = vertexPosition;

    // Calculate world-space position
    fragPosition = vec3(
        matModel * vec4(vertexPosition, 1.0)
    );

    // Transform surface normal
    fragNormal = normalize(
        mat3(matNormal) * vertexNormal
    );

    // Pass texture coordinates and color
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;

    // Calculate clip-space position
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}