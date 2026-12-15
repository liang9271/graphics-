#version 330 core

layout(location = 0) out vec4 fragmentColor;

in vec3 worldPosition;
in vec3 normal;
in vec2 texCoord;

uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform vec4 lightPosWorld;
uniform vec4 eyePosWorld;
uniform vec3 specularComponent;
uniform float shininess;
uniform float lightIntensity;

void main(void)
{
    vec3 surfaceNormal = normalize(normal);
    vec3 lightDirection = normalize(lightPosWorld.xyz - worldPosition);
    vec3 viewDirection = normalize(eyePosWorld.xyz - worldPosition);
    vec3 halfVector = normalize(lightDirection + viewDirection);

    vec3 diffuseColor = texture(diffuseTexture, texCoord).rgb;
    float specularMap = texture(specularTexture, texCoord).r;
    float diffuse = max(dot(surfaceNormal, lightDirection), 0.0);
    float specular = 0.0;
    if (diffuse > 0.0) {
        specular = pow(max(dot(surfaceNormal, halfVector), 0.0), shininess);
    }

    vec3 color = 0.08 * diffuseColor + lightIntensity *
        (diffuseColor * diffuse +
         specularComponent * specularMap * specular);
    fragmentColor = vec4(color, 1.0);
}
