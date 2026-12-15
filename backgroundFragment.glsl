#version 330 core

layout(location = 0) out vec4 fragmentColor;

uniform vec2 resolution;
uniform float time;

float hash21(vec2 p) // random looking
{
    p = fract(p * vec2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return fract(p.x * p.y);
}

float noise(vec2 p) // smoothy blend the value
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0f - 2.0f * f);

    float a = hash21(i);
    float b = hash21(i + vec2(1.0f, 0.0f));
    float c = hash21(i + vec2(0.0f, 1.0f));
    float d = hash21(i + vec2(1.0f, 1.0f));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) // combine the noise 5 times and give it couldy texture
{
    float value = 0.0f;
    float amplitude = 0.5f;
    for (int i = 0; i < 5; ++i) {
        value += amplitude * noise(p);
        p = p * 2.03f + vec2(17.1f, 9.2f);
        amplitude *= 0.5f;
    }
    return value;
}

void main(void)
{
    vec2 uv = (gl_FragCoord.xy - 0.5f * resolution) / resolution.y;

    vec3 color = mix(vec3(0.004f, 0.006f, 0.025f),
                     vec3(0.018f, 0.010f, 0.075f),
                     clamp(length(uv) * 0.7f, 0.0f, 1.0f));

    float angle = atan(uv.y, uv.x);
    float radius = length(uv);
    vec2 galaxyUv = uv;
    galaxyUv.y *= 0.52f;

    float warp = fbm(galaxyUv * 3.2f + vec2(-0.4f, 0.15f));
    float arms = sin(angle * 2.0f - radius * 11.0f + warp * 3.0f);
    float disk = exp(-radius * 2.8f);
    float armGlow = smoothstep(-0.15f, 0.95f, arms) * disk;

    vec3 nebula = vec3(0.18f, 0.07f, 0.38f) * armGlow;
    nebula += vec3(0.05f, 0.20f, 0.48f) *
              smoothstep(0.48f, 0.9f, fbm(galaxyUv * 5.0f - 2.0f)) *
              disk;
    nebula += vec3(0.45f, 0.18f, 0.52f) *
              exp(-radius * 5.0f) * (0.45f + 0.55f * warp);
    color += nebula;

    vec2 starGrid = uv * vec2(resolution.x / resolution.y, 1.0f) * 180.0f;
    vec2 cell = floor(starGrid);
    vec2 local = fract(starGrid) - 0.5f;
    float starSeed = hash21(cell);
    vec2 offset = vec2(hash21(cell + 17.0f),
                       hash21(cell + 83.0f)) - 0.5f;
    float starDistance = length(local - offset * 0.72f);
    float star = smoothstep(0.065f, 0.0f, starDistance)
               * step(0.985f, starSeed);
    float twinkle = 0.72f + 0.28f * sin(time * (1.0f + starSeed * 3.0f)
                                        + starSeed * 31.0f);
    star *= twinkle;
    color += vec3(0.72f, 0.82f, 1.0f) * star * 2.2f;

    float dust = fbm(uv * 7.0f);
    color *= 0.86f + 0.14f * dust;
    fragmentColor = vec4(color, 1.0f);
}
