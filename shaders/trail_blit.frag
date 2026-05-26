#version 430 core

in vec2 vUv;
uniform sampler2D uScreenTex;
uniform float uDecay;
uniform float uChromaticAberration;
uniform float uVignetteStrength;
uniform float uVignetteRadius;
out vec4 fragColor;

vec3 sampleScene(vec2 uv) {
    vec2 dir = uv - vec2(0.5);
    float dist = length(dir);
    vec2 offset = vec2(0.0);
    if (dist > 0.000001 && uChromaticAberration > 0.0) {
        offset = (dir / dist) * (uChromaticAberration * 0.0015 * dist);
    }

    float red = texture(uScreenTex, uv + offset).r;
    float green = texture(uScreenTex, uv).g;
    float blue = texture(uScreenTex, uv - offset).b;
    return vec3(red, green, blue);
}

vec3 applyVignette(vec3 color, vec2 uv) {
    float dist = length(uv - vec2(0.5));
    float vignette = smoothstep(uVignetteRadius, uVignetteRadius - 0.45, dist);
    return color * mix(1.0, vignette, uVignetteStrength);
}

void main() {
    vec3 color = sampleScene(vUv) * (1.0 - uDecay);
    fragColor = vec4(applyVignette(color, vUv), 1.0);
}
