#version 330 core
in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uCurrent;
uniform sampler2D uHistory;
uniform sampler2D uDepth;
uniform mat4 uInvViewProj;
uniform mat4 uPrevViewProj;
uniform vec2 uTexelSize;
uniform float uHistoryWeight;
uniform int uHasHistory;

float luminance(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}

void main() {
    vec3 current = texture(uCurrent, vUv).rgb;
    float depth = texture(uDepth, vUv).r;

    // Reconstruct world position from depth
    vec4 ndc = vec4(vUv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 worldH = uInvViewProj * ndc;
    vec3 worldPos = worldH.xyz / max(worldH.w, 1e-6);

    // Reproject into previous frame
    vec4 prevClip = uPrevViewProj * vec4(worldPos, 1.0);
    vec2 prevUv = (prevClip.xy / max(prevClip.w, 1e-6)) * 0.5 + 0.5;

    bool valid = uHasHistory != 0 && prevUv.x >= 0.0 && prevUv.x <= 1.0 && prevUv.y >= 0.0 && prevUv.y <= 1.0 && prevClip.w > 0.0;

    vec3 history = current;
    if (valid) {
        history = texture(uHistory, prevUv).rgb;

        // 3x3 neighborhood min/max clamp (reduces ghosting)
        vec3 nmin = current;
        vec3 nmax = current;
        for (int y = -1; y <= 1; y++) {
            for (int x = -1; x <= 1; x++) {
                vec3 s = texture(uCurrent, vUv + vec2(float(x), float(y)) * uTexelSize).rgb;
                nmin = min(nmin, s);
                nmax = max(nmax, s);
            }
        }
        history = clamp(history, nmin, nmax);
    }

    float w = valid ? uHistoryWeight : 0.0;
    float lumDelta = abs(luminance(current) - luminance(history));
    w *= 1.0 - clamp(lumDelta * 2.0, 0.0, 0.5);

    vec3 result = mix(current, history, w);
    fragColor = vec4(result, 1.0);
}