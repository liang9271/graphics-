#version 330 core

layout(location = 0) out vec4 fragmentColor;

in vec3 normal;

uniform vec3 sunColor;

void main(void)
{
    float facing = max(dot(normalize(normal), vec3(0.0, 0.0, 1.0)), 0.0);
    float brightness = 0.35 + 0.65 * facing;
    fragmentColor = vec4(sunColor * brightness, 1.0);
}
