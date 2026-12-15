#version 330 core

layout(location=0) in vec3 in_Position;
layout(location=1) in vec3 in_Normal;
layout(location=2) in vec2 in_TexCoord;

uniform mat4 projMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;
uniform mat4 normalMatrix;

out vec3 worldPosition;
out vec3 normal;
out vec2 texCoord;

void main(void)
{
    normal = normalize((normalMatrix * vec4(in_Normal, 0.0)).xyz);
    texCoord = in_TexCoord;

    vec4 vertexWorldPos = modelMatrix * vec4(in_Position, 1.0);
    worldPosition = vertexWorldPos.xyz;

    gl_Position = projMatrix * viewMatrix * vertexWorldPos;
}