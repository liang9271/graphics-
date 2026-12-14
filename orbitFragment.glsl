#version 330 core

layout(location = 0) out vec4 fragmentColor;

uniform vec3 orbitColor;

void main(void)
{
    fragmentColor = vec4(orbitColor, 1.0);
}
