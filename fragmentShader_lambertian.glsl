#version 330 core

in vec3 worldPosition;
in vec3 normal;

uniform vec4 lightPosWorld;
uniform vec3 diffuseColor;
uniform float lightIntensity;

layout(location = 0) out vec4 fragmentColor;

void main(void)
{
    vec3 surfaceNormal = normalize(normal);
    vec3 lightDirection = normalize(lightPosWorld.xyz - worldPosition);
    float diffuse = max(dot(surfaceNormal, lightDirection), 0.0);
    vec3 color = lightIntensity * diffuseColor * diffuse;
    fragmentColor = vec4(color, 1.0);
}
