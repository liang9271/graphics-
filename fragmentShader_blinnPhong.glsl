#version 330 core

in vec3 worldPosition;
in vec3 normal;

uniform vec4 lightPosWorld;
uniform vec4 eyePosWorld;
uniform vec3 diffuseColor;
uniform vec3 specularColor;
uniform float shininess;
uniform float lightIntensity;

layout(location = 0) out vec4 fragmentColor;

void main(void)
{
    vec3 surfaceNormal = normalize(normal);
    vec3 lightDirection = normalize(lightPosWorld.xyz - worldPosition);
    vec3 viewDirection = normalize(eyePosWorld.xyz - worldPosition);
    vec3 halfVector = normalize(lightDirection + viewDirection);

    float diffuse = max(dot(surfaceNormal, lightDirection), 0.0);
    float specular = pow(max(dot(surfaceNormal, halfVector), 0.0), shininess);
    vec3 color = lightIntensity *
                 (diffuseColor * diffuse + specularColor * specular);
    fragmentColor = vec4(color, 1.0);
}
