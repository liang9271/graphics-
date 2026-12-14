#version 330 core

layout(location = 0) in vec2 inPosition;

void main(void)
{
    gl_Position = vec4(inPosition, 0.999f, 1.0f);
}
