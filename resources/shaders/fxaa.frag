#version 330 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uColor;
uniform vec2 uTexelSize; // 1/width, 1/height

// Quality knobs
const float EDGE_THRESHOLD_MIN = 0.0312;
const float EDGE_THRESHOLD_MAX = 0.125;
const float SUBPIX_QUALITY = 0.75;
const int ITERATIONS = 12;
const float QUALITY[12] = float[12](1.0, 1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 4.0, 8.0);

float luminance(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}

void main() {
    vec3 colorCenter = texture(uColor, vUv).rgb;
    float lumaCenter = luminance(colorCenter);

    float lumaDown  = luminance(texture(uColor, vUv + vec2(0.0, -uTexelSize.y)).rgb);
    float lumaUp    = luminance(texture(uColor, vUv + vec2(0.0,  uTexelSize.y)).rgb);
    float lumaLeft  = luminance(texture(uColor, vUv + vec2(-uTexelSize.x, 0.0)).rgb);
    float lumaRight = luminance(texture(uColor, vUv + vec2( uTexelSize.x, 0.0)).rgb);

    float lumaMin = min(lumaCenter, min(min(lumaDown, lumaUp), min(lumaLeft, lumaRight)));
    float lumaMax = max(lumaCenter, max(max(lumaDown, lumaUp), max(lumaLeft, lumaRight)));
    float lumaRange = lumaMax - lumaMin;

    if (lumaRange < max(EDGE_THRESHOLD_MIN, lumaMax * EDGE_THRESHOLD_MAX)) {
        fragColor = vec4(colorCenter, 1.0);
        return;
    }

    float lumaDownLeft  = luminance(texture(uColor, vUv + vec2(-uTexelSize.x, -uTexelSize.y)).rgb);
    float lumaUpRight   = luminance(texture(uColor, vUv + vec2( uTexelSize.x,  uTexelSize.y)).rgb);
    float lumaUpLeft    = luminance(texture(uColor, vUv + vec2(-uTexelSize.x,  uTexelSize.y)).rgb);
    float lumaDownRight = luminance(texture(uColor, vUv + vec2( uTexelSize.x, -uTexelSize.y)).rgb);

    float lumaDownUp = lumaDown + lumaUp;
    float lumaLeftRight = lumaLeft + lumaRight;
    float lumaCorners = lumaDownLeft + lumaDownRight + lumaUpLeft + lumaUpRight;

    float edgeHorz = abs(-2.0 * lumaLeft + lumaDownLeft + lumaUpLeft) + abs(-2.0 * lumaCenter + lumaDown + lumaUp) * 2.0 + abs(-2.0 * lumaRight + lumaDownRight + lumaUpRight);
    float edgeVert = abs(-2.0 * lumaUp + lumaUpLeft + lumaUpRight) + abs(-2.0 * lumaCenter + lumaLeft + lumaRight) * 2.0 + abs(-2.0 * lumaDown + lumaDownLeft + lumaDownRight);

    bool isHorizontal = edgeHorz >= edgeVert;

    float luma1 = isHorizontal ? lumaDown : lumaLeft;
    float luma2 = isHorizontal ? lumaUp : lumaRight;
    float gradient1 = luma1 - lumaCenter;
    float gradient2 = luma2 - lumaCenter;
    bool is1Steepest = abs(gradient1) >= abs(gradient2);
    float gradientScaled = 0.25 * max(abs(gradient1), abs(gradient2));

    float stepLength = isHorizontal ? uTexelSize.y : uTexelSize.x;
    float lumaLocalAverage = 0.0;
    if (is1Steepest) {
        stepLength = -stepLength;
        lumaLocalAverage = 0.5 * (luma1 + lumaCenter);
    } else {
        lumaLocalAverage = 0.5 * (luma2 + lumaCenter);
    }

    vec2 currentUv = vUv;
    if (isHorizontal) currentUv.y += stepLength * 0.5;
    else currentUv.x += stepLength * 0.5;

    vec2 offset = isHorizontal ? vec2(uTexelSize.x, 0.0) : vec2(0.0, uTexelSize.y);
    vec2 uv1 = currentUv - offset;
    vec2 uv2 = currentUv + offset;

    float lumaEnd1 = luminance(texture(uColor, uv1).rgb) - lumaLocalAverage;
    float lumaEnd2 = luminance(texture(uColor, uv2).rgb) - lumaLocalAverage;
    bool reached1 = abs(lumaEnd1) >= gradientScaled;
    bool reached2 = abs(lumaEnd2) >= gradientScaled;
    bool reachedBoth = reached1 && reached2;

    if (!reached1) uv1 -= offset;
    if (!reached2) uv2 += offset;

    if (!reachedBoth) {
        for (int i = 2; i < ITERATIONS; i++) {
            if (!reached1) {
                lumaEnd1 = luminance(texture(uColor, uv1).rgb) - lumaLocalAverage;
                reached1 = abs(lumaEnd1) >= gradientScaled;
            }
            if (!reached2) {
                lumaEnd2 = luminance(texture(uColor, uv2).rgb) - lumaLocalAverage;
                reached2 = abs(lumaEnd2) >= gradientScaled;
            }
            reachedBoth = reached1 && reached2;
            if (reachedBoth) break;
            float q = QUALITY[i];
            if (!reached1) uv1 -= offset * q;
            if (!reached2) uv2 += offset * q;
        }
    }

    float dist1 = isHorizontal ? (vUv.x - uv1.x) : (vUv.y - uv1.y);
    float dist2 = isHorizontal ? (uv2.x - vUv.x) : (uv2.y - vUv.y);
    bool isDirection1 = dist1 < dist2;
    float distFinal = min(dist1, dist2);
    float edgeThickness = dist1 + dist2;
    float pixelOffset = -distFinal / edgeThickness + 0.5;

    bool isLumaCenterSmaller = lumaCenter < lumaLocalAverage;
    bool correctVariation = ((isDirection1 ? lumaEnd1 : lumaEnd2) < 0.0) != isLumaCenterSmaller;
    float finalOffset = correctVariation ? pixelOffset : 0.0;

    float lumaAverage = (1.0 / 12.0) * (2.0 * (lumaDownUp + lumaLeftRight) + lumaCorners);
    float subPixelOffset1 = clamp(abs(lumaAverage - lumaCenter) / lumaRange, 0.0, 1.0);
    float subPixelOffset2 = (-2.0 * subPixelOffset1 + 3.0) * subPixelOffset1 * subPixelOffset1;
    float subPixelOffsetFinal = subPixelOffset2 * subPixelOffset2 * SUBPIX_QUALITY;
    finalOffset = max(finalOffset, subPixelOffsetFinal);

    vec2 finalUv = vUv;
    if (isHorizontal) finalUv.y += finalOffset * stepLength;
    else finalUv.x += finalOffset * stepLength;

    fragColor = texture(uColor, finalUv);
}