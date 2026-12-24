/*
 * Copyright (c) 2020 - 2026 ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "tvgGlShaderSrc.h"

#define TVG_COMPOSE_SHADER(shader) #shader

const char* STR_LINEAR_GRADIENT_BLOCK =
    "layout(std140) uniform GradientInfo {\n"
    "    vec4 nStops;\n"
    "    vec2 gradStartPos;\n"
    "    vec2 gradEndPos;\n"
    "    vec4 stopPoints[4];\n"
    "    vec4 stopColors[16];\n"
    "    mat3 invTransform;\n"
    "} uGradientInfo;\n";

const char* STR_RADIAL_GRADIENT_BLOCK =
    "layout(std140) uniform GradientInfo {\n"
    "    vec4 nStops;\n"
    "    vec4 centerPos;\n"
    "    vec2 radius;\n"
    "    vec4 stopPoints[4];\n"
    "    vec4 stopColors[16];\n"
    "    mat3 invTransform;\n"
    "} uGradientInfo;\n";

const char* STR_CONIC_GRADIENT_BLOCK =
    "layout(std140) uniform GradientInfo {\n"
    "    vec4 nStops;\n"
    "    vec4 stopPoints[4];\n"
    "    vec4 stopColors[16];\n"
    "    mat3 invTransform;\n"
    "} uGradientInfo;\n";

const char* COLOR_VERT_SHADER = TVG_COMPOSE_SHADER(
    uniform float uDepth;                                           \n
    uniform mat3 uViewMatrix;                                       \n
    layout(location = 0) in vec2 aLocation;                         \n
    layout(location = 1) in vec4 aColor;                            \n
    out vec4 vColor;                                                \n
                                                                    \n 
    void main()                                                     \n 
    {                                                               \n
        vec3 pos = uViewMatrix * vec3(aLocation, 1.0);              \n
        gl_Position = vec4(pos.xy, uDepth, 1.0);                    \n
        vColor = aColor;                                            \n
    }                                                               \n);

const char* COLOR_FRAG_SHADER = TVG_COMPOSE_SHADER(
    in vec4 vColor;                                          \n
    out vec4 FragColor;                                      \n
                                                             \n 
    void main()                                              \n 
    {                                                        \n
        vec4 uColor = vColor;                                \n
        FragColor = vec4(uColor.rgb * uColor.a, uColor.a);   \n
    }                                                        \n);

const char* STR_GRADIENT_VERT_BODY = TVG_COMPOSE_SHADER(
    uniform float uDepth;                                             \n
    uniform mat3 uViewMatrix;                                         \n
    layout(location = 0) in vec2 aLocation;                           \n
    out vec2 vPos;                                                    \n
    void main()                                                       \n
    {                                                                 \n
        vec3 glPos = uViewMatrix * vec3(aLocation, 1.0);               \n
        gl_Position = vec4(glPos.xy, uDepth, 1.0);                     \n
        vec3 pos = uGradientInfo.invTransform * vec3(aLocation, 1.0);  \n
        vPos = pos.xy;                                                \n
    }                                                                 \n
);

const char* STR_GRADIENT_FRAG_COMMON_VARIABLES = TVG_COMPOSE_SHADER(
    const int MAX_STOP_COUNT = 16;                                                                          \n
    in vec2 vPos;                                                                                           \n
);

const char* STR_GRADIENT_FRAG_COMMON_FUNCTIONS = TVG_COMPOSE_SHADER(
    float gradientStep(float edge0, float edge1, float x)                                                   \n
    {                                                                                                       \n
        // linear                                                                                           \n
        x = clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);                                                 \n
        return x;                                                                                           \n
    }                                                                                                       \n
                                                                                                            \n
    float gradientStop(int index)                                                                           \n
    {                                                                                                       \n
        if (index >= MAX_STOP_COUNT) index = MAX_STOP_COUNT - 1;                                            \n
        int i = index / 4;                                                                                  \n
        int j = index % 4;                                                                                  \n
        return uGradientInfo.stopPoints[i][j];                                                              \n
    }                                                                                                       \n
                                                                                                            \n
    float gradientWrap(float d)                                                                             \n
    {                                                                                                       \n
        int spread = int(uGradientInfo.nStops[2]);                                                          \n
        if (spread == 0) return clamp(d, 0.0, 1.0);                                                         \n
                                                                                                            \n
        if (spread == 1) { /* Reflect */                                                                    \n
            float n = mod(d, 2.0);                                                                          \n
            if (n > 1.0) {                                                                                  \n
                n = 2.0 - n;                                                                                \n
            }                                                                                               \n
            return n;                                                                                       \n
        }                                                                                                   \n
        if (spread == 2) {  /* Repeat */                                                                    \n
            float n = mod(d, 1.0);                                                                          \n
            if (n < 0.0) {                                                                                  \n
                n += 1.0 + n;                                                                               \n
            }                                                                                               \n
            return n;                                                                                       \n
        }                                                                                                   \n
    }                                                                                                       \n
                                                                                                            \n
    vec4 gradient(float t, float d, float l)                                                                \n
    {                                                                                                       \n
        float dist = d * 2.0 / l;                                                                           \n
        vec4 col = vec4(0.0);                                                                               \n
        int i = 0;                                                                                          \n
        int count = int(uGradientInfo.nStops[0]);                                                           \n
        if (t <= gradientStop(0)) {                                                                         \n
            col = uGradientInfo.stopColors[0];                                                              \n
        } else if (t >= gradientStop(count - 1)) {                                                          \n
            col = uGradientInfo.stopColors[count - 1];                                                      \n
            if (int(uGradientInfo.nStops[2]) == 2 && (1.0 - t) < dist) {                                    \n
                float dd = (1.0 - t) / dist;                                                                \n
                float alpha =  dd;                                                                          \n
                col *= alpha;                                                                               \n
                col += uGradientInfo.stopColors[0] * (1. - alpha);                                          \n
            }                                                                                               \n
        } else {                                                                                            \n
            for (i = 0; i < count - 1; ++i) {                                                               \n
                float stopi = gradientStop(i);                                                              \n
                float stopi1 = gradientStop(i + 1);                                                         \n
                if (t >= stopi && t <= stopi1) {                                                            \n
                    col = (uGradientInfo.stopColors[i] * (1. - gradientStep(stopi, stopi1, t)));            \n
                    col += (uGradientInfo.stopColors[i + 1] * gradientStep(stopi, stopi1, t));              \n
                    if (int(uGradientInfo.nStops[2]) == 2 && abs(d) > dist) {                               \n
                        if (i == 0 && (t - stopi) < dist) {                                                 \n
                            float dd = (t - stopi) / dist;                                                  \n
                            float alpha = dd;                                                               \n
                            col *= alpha;                                                                   \n
                            vec4 nc = uGradientInfo.stopColors[0] * (1.0 - (t - stopi));                    \n
                            nc += uGradientInfo.stopColors[count - 1] * (t - stopi);                        \n
                            col += nc * (1.0 - alpha);                                                      \n
                        } else if (i == count - 2 && (1.0 - t) < dist) {                                    \n
                            float dd = (1.0 - t) / dist;                                                    \n
                            float alpha =  dd;                                                              \n
                            col *= alpha;                                                                   \n
                            col += (uGradientInfo.stopColors[0]) * (1.0 - alpha);                           \n
                        }                                                                                   \n
                    }                                                                                       \n
                    break;                                                                                  \n
                }                                                                                           \n
            }                                                                                               \n
        }                                                                                                   \n
        return col;                                                                                         \n
    }                                                                                                       \n
                                                                                                            \n
    vec3 ScreenSpaceDither(vec2 vScreenPos)                                                                 \n
    {                                                                                                       \n
        vec3 vDither = vec3(dot(vec2(171.0, 231.0), vScreenPos.xy));                                        \n
        vDither.rgb = fract(vDither.rgb / vec3(103.0, 71.0, 97.0));                                         \n
        return vDither.rgb / 255.0;                                                                         \n
    }                                                                                                       \n
);

const char* STR_GRADIENT_MAIN = TVG_COMPOSE_SHADER(
    out vec4 FragColor;                                                                                     \n
    void main()                                                                                             \n
    {                                                                                                       \n
        FragColor = gradientColor(vPos);                                                                    \n
    }                                                                                                       \n
);

const char* STR_LINEAR_GRADIENT_FUNCTIONS = TVG_COMPOSE_SHADER(
    vec4 gradientColor(vec2 pos)                                                                            \n
    {                                                                                                       \n
        vec2 st = uGradientInfo.gradStartPos;                                                               \n
        vec2 ed = uGradientInfo.gradEndPos;                                                                 \n
        vec2 ba = ed - st;                                                                                  \n
        float d = dot(pos - st, ba) / dot(ba, ba);                                                          \n
        float t = gradientWrap(d);                                                                          \n
        vec4 color = gradient(t, d, length(pos - st));                                                      \n
        return vec4(color.rgb * color.a, color.a);                                                          \n
    }                                                                                                       \n
);

// TODO: Precompute radial_matrix, f, r1n, inv_r1, d_radius_sign, is_focal_on_circle, is_well_behaved, is_swapped in CPU as a uniform
const char* STR_RADIAL_GRADIENT_FUNCTIONS = TVG_COMPOSE_SHADER(
    mat3 radial_matrix(vec2 p0, vec2 p1)                                                                    \n
    {                                                                                                       \n
        mat3 a = mat3(0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0);                                        \n
        mat3 b = mat3(p1.y - p0.y, p0.x - p1.x, 0.0, p1.x - p0.x, p1.y - p0.y, 0.0, p0.x, p0.y, 1.0);       \n
        return a * inverse(b);                                                                              \n
    }                                                                                                       \n
                                                                                                            \n
    vec2 compute_radial_t(vec2 c0, float r0, vec2 c1, float r1, vec2 pos)                                   \n
    {                                                                                                       \n
        const float scalar_nearly_zero = 2.44140625e-4;                                                     \n
        float d_center = distance(c0, c1);                                                                  \n
        float d_radius = r1 - r0;                                                                           \n
        bool radial = d_center < scalar_nearly_zero;                                                        \n
        bool strip = abs(d_radius) < scalar_nearly_zero;                                                    \n
                                                                                                            \n
        if (radial) {                                                                                       \n
            if (strip) return vec2(0.0, -1.0);                                                              \n
                                                                                                            \n
            float scale = 1.0 / d_radius;                                                                   \n
            float scale_sign = sign(d_radius);                                                              \n
            float bias = r0 / d_radius;                                                                     \n
            vec2 pt = (pos - c0) * scale;                                                                   \n
            float t = length(pt) * scale_sign - bias;                                                       \n
            return vec2(t, 1.0);                                                                            \n
        } else if (strip) {                                                                                 \n
            mat3 transform = radial_matrix(c0, c1);                                                         \n
            float r = r0 / d_center;                                                                        \n
            float r_2 = r * r;                                                                              \n
            vec2 pt = (transform * vec3(pos.xy, 1.0)).xy;                                                   \n
            float t = r_2 - pt.y * pt.y;                                                                    \n
                                                                                                            \n
            if (t < 0.0) return vec2(0.0, -1.0);                                                            \n
                                                                                                            \n
            t = pt.x + sqrt(t);                                                                             \n
            return vec2(t, 1.0);                                                                            \n
        } else {                                                                                            \n
            float f = r0 / (r0 - r1);                                                                       \n
            bool is_swapped = abs(f - 1.0) < scalar_nearly_zero;                                            \n
            vec2 c0p = is_swapped ? c1 : c0;                                                                \n
            vec2 c1p = is_swapped ? c0 : c1;                                                                \n
            float fp = is_swapped ? 0.0 : f;                                                                \n
            vec2 cf = c0p * (1.0 - fp) + c1p * fp;                                                          \n
            mat3 transform = radial_matrix(cf, c1p);                                                        \n
                                                                                                            \n
            float scale_x = abs(1.0 - fp);                                                                  \n
            float scale_y = scale_x;                                                                        \n
            float r1n = abs(r1 - r0) / d_center;                                                            \n
            bool is_focal_on_circle = abs(r1n - 1.0) < scalar_nearly_zero;                                  \n
            if (is_focal_on_circle) {                                                                       \n
                scale_x *= 0.5;                                                                             \n
                scale_y *= 0.5;                                                                             \n
            } else {                                                                                        \n
                float denom = r1n * r1n - 1.0;                                                              \n
                scale_x *= r1n / denom;                                                                     \n
                scale_y /= sqrt(abs(denom));                                                                \n
            }                                                                                               \n
            transform = mat3(scale_x, 0.0, 0.0, 0.0, scale_y, 0.0, 0.0, 0.0, 1.0) * transform;              \n
                                                                                                            \n
            vec2 pt = (transform * vec3(pos.xy, 1.0)).xy;                                                   \n
                                                                                                            \n
            float inv_r1 = 1.0 / r1n;                                                                       \n
            float d_radius_sign = sign(1.0 - fp);                                                           \n
                                                                                                            \n
            float x_t = -1.0;                                                                               \n
            if (is_focal_on_circle) x_t = dot(pt, pt) / pt.x;                                               \n
            else if (r1n > 1.0) x_t = length(pt) - pt.x * inv_r1;                                           \n
            else {                                                                                          \n
                float discriminant = pt.x * pt.x - pt.y * pt.y;                                             \n
                float root = sqrt(max(discriminant, 0.0));                                                  \n
                float s = (is_swapped == (d_radius_sign > 0.0)) ? 1.0 : -1.0;                               \n
                x_t = s * root - pt.x * inv_r1;                                                             \n
                if (discriminant < 0.0 || x_t < 0.0) return vec2(is_swapped ? 0.0 : 1.0, 1.0);              \n
            }                                                                                               \n
            float t = fp + d_radius_sign * x_t;                                                             \n
            if (is_swapped) t = 1.0 - t;                                                                    \n
            return vec2(t, 1.0);                                                                            \n
        }                                                                                                   \n
    }                                                                                                       \n
                                                                                                            \n
    vec4 gradientColor(vec2 pos)                                                                            \n
    {                                                                                                       \n
        vec2 res = compute_radial_t(uGradientInfo.centerPos.xy,                                             \n
                                    uGradientInfo.radius.x,                                                 \n
                                    uGradientInfo.centerPos.zw,                                             \n
                                    uGradientInfo.radius.y,                                                 \n
                                    pos);                                                                   \n
        if (res.y < 0.0) return vec4(0.0, 0.0, 0.0, 0.0);                                                   \n
                                                                                                            \n
        float t = gradientWrap(res.x);                                                                      \n
        vec4 color = gradient(t, res.x, length(pos - uGradientInfo.centerPos.xy));                          \n
        return vec4(color.rgb * color.a, color.a);                                                          \n
    }                                                                                                       \n
);

const char* STR_CONIC_GRADIENT_FUNCTIONS = TVG_COMPOSE_SHADER(
    vec4 gradientColor(vec2 pos)                                                                            \n
    {                                                                                                       \n
        float width = fwidth(pos.y);                                                                        \n
        vec4 color;                                                                                         \n
        if (pos.x >= 0.0 && abs(pos.y) < 0.5 * width) {                                                     \n
            int count = int(uGradientInfo.nStops[0]);                                                       \n
            float coverage = pos.y / width + 0.5;                                                           \n
            // Seam coverage averages premultiplied colors, unlike gradient interpolation.
            vec4 first = uGradientInfo.stopColors[0];                                                       \n
            vec4 last = uGradientInfo.stopColors[count - 1];                                                \n
            return mix(vec4(last.rgb * last.a, last.a), vec4(first.rgb * first.a, first.a), coverage);      \n
        } else {                                                                                            \n
            const float INV_TWO_PI = 0.15915494309189535;                                                   \n
            float t = fract(atan(pos.y, pos.x) * INV_TWO_PI);                                               \n
            color = gradient(t, 0.0, 1.0);                                                                  \n
        }                                                                                                   \n
        return vec4(color.rgb * color.a, color.a);                                                          \n
    }                                                                                                       \n
);

const char* IMAGE_VERT_SHADER = TVG_COMPOSE_SHADER(
    uniform float uDepth;                                                                   \n
    uniform mat3 uViewMatrix;                                                               \n
    layout (location = 0) in vec2 aLocation;                                                \n
    layout (location = 1) in vec2 aUV;                                                      \n
    layout (location = 2) in float aOpacity;                                                \n
    out vec2 vUV;                                                                           \n
    flat out float vOpacity;                                                                \n
                                                                                            \n
    void main()                                                                             \n
    {                                                                                       \n
        vUV = aUV;                                                                          \n
        vOpacity = aOpacity;                                                                \n
        vec3 pos = uViewMatrix * vec3(aLocation, 1.0);                                     \n
        gl_Position = vec4(pos.xy, uDepth, 1.0);                                            \n
    }                                                                                       \n
);

const char* IMAGE_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uTexture;                                                             \n
    in vec2 vUV;                                                                            \n
    flat in float vOpacity;                                                                 \n
    out vec4 FragColor;                                                                     \n
                                                                                            \n
    void main()                                                                             \n
    {                                                                                       \n
        FragColor = texture(uTexture, vUV) * vOpacity / 255.0;                              \n
   }                                                                                        \n
);

const char* MASK_VERT_SHADER = TVG_COMPOSE_SHADER(
    uniform float uDepth;                                   \n
    layout(location = 0) in vec2 aLocation;                 \n
    layout(location = 1) in vec2 aUV;                       \n
    out vec2  vUV;                                          \n
                                                            \n
    void main()                                             \n
    {                                                       \n
        vUV = aUV;                                          \n
        gl_Position = vec4(aLocation, uDepth, 1.0);         \n
    }                                                       \n
);


const char* MASK_ALPHA_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                          \n
    uniform sampler2D uMaskTexture;                         \n
    in vec2 vUV;                                            \n
    out vec4 FragColor;                                     \n
                                                            \n
    void main()                                             \n
    {                                                       \n
        vec4 srcColor = texture(uSrcTexture, vUV);          \n
        vec4 maskColor = texture(uMaskTexture, vUV);        \n
        FragColor = srcColor * maskColor.a;                 \n
    }                                                       \n
);

const char* MASK_INV_ALPHA_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                              \n
    uniform sampler2D uMaskTexture;                             \n
    in vec2 vUV;                                                \n
    out vec4 FragColor;                                         \n
                                                                \n
    void main()                                                 \n
    {                                                           \n
        vec4 srcColor = texture(uSrcTexture, vUV);              \n
        vec4 maskColor = texture(uMaskTexture, vUV);            \n
        FragColor = srcColor *(1.0 - maskColor.a);              \n
    }                                                           \n
);

const char* MASK_LUMA_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                                                                  \n
    uniform sampler2D uMaskTexture;                                                                                 \n
    in vec2 vUV;                                                                                                    \n
    out vec4 FragColor;                                                                                             \n
                                                                                                                    \n
    void main()
    {                                                                                                               \n
        vec4 srcColor = texture(uSrcTexture, vUV);                                                                  \n
        vec4 maskColor = texture(uMaskTexture, vUV);                                                                \n
                                                                                                                    \n
        if (maskColor.a > 0.000001) {                                                                               \n
            maskColor = vec4(maskColor.rgb / maskColor.a, maskColor.a);                                             \n
        }                                                                                                           \n
                                                                                                                    \n
        FragColor = srcColor * dot(maskColor.rgb, vec3(0.2125, 0.7154, 0.0721)) * maskColor.a;                      \n
    }                                                                                                               \n
);

const char* MASK_INV_LUMA_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                                      \n
    uniform sampler2D uMaskTexture;                                                     \n
    in vec2 vUV;                                                                        \n
    out vec4 FragColor;                                                                 \n
                                                                                        \n
    void main()                                                                         \n
    {                                                                                   \n
        vec4 srcColor = texture(uSrcTexture, vUV);                                      \n
        vec4 maskColor = texture(uMaskTexture, vUV);                                    \n
        float luma = dot(maskColor.rgb, vec3(0.2125, 0.7154, 0.0721));                  \n
        FragColor = srcColor * (1.0 - luma);                                            \n
    }                                                                                   \n
);

const char* MASK_ADD_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                      \n
    uniform sampler2D uMaskTexture;                                     \n
    in vec2 vUV;                                                        \n
    out vec4 FragColor;                                                 \n
                                                                        \n
    void main()                                                         \n
    {                                                                   \n
        vec4 srcColor = texture(uSrcTexture, vUV);                      \n
        vec4 maskColor = texture(uMaskTexture, vUV);                    \n
        vec4 color = srcColor + maskColor * (1.0 - srcColor.a);         \n
        FragColor = min(color, vec4(1.0, 1.0, 1.0, 1.0)) ;              \n
    }                                                                   \n
);

const char* MASK_SUB_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                          \n
    uniform sampler2D uMaskTexture;                                         \n
    in vec2 vUV;                                                            \n
    out vec4 FragColor;                                                     \n
                                                                            \n
    void main()                                                             \n
    {                                                                       \n
        vec4 srcColor = texture(uSrcTexture, vUV);                          \n
        vec4 maskColor = texture(uMaskTexture, vUV);                        \n
        float a = srcColor.a - maskColor.a;                                 \n
                                                                            \n
        if (a < 0.0 || srcColor.a == 0.0) {                                 \n
            FragColor = vec4(0.0, 0.0, 0.0, 0.0);                           \n
        } else {                                                            \n
            vec3 srcRgb = srcColor.rgb / srcColor.a;                        \n
            FragColor = vec4(srcRgb * a, a);                                \n
        }                                                                   \n
    }                                                                       \n
);

const char* MASK_INTERSECT_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                          \n
    uniform sampler2D uMaskTexture;                                         \n
    in vec2 vUV;                                                            \n
    out vec4 FragColor;                                                     \n
                                                                            \n
    void main()                                                             \n
    {                                                                       \n
        vec4 srcColor = texture(uSrcTexture, vUV);                          \n
        vec4 maskColor = texture(uMaskTexture, vUV);                        \n
        FragColor = maskColor * srcColor.a;                                 \n
    }                                                                       \n
);

const char* MASK_DIFF_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                          \n
    uniform sampler2D uMaskTexture;                                         \n
    in vec2 vUV;                                                            \n
    out vec4 FragColor;                                                     \n
                                                                            \n
    void main()                                                             \n
    {                                                                       \n
        vec4 srcColor = texture(uSrcTexture, vUV);                          \n
        vec4 maskColor = texture(uMaskTexture, vUV);                        \n
        float da = srcColor.a - maskColor.a;                                \n
        if (da == 0.0) {                                                    \n
            FragColor = vec4(0.0, 0.0, 0.0, 0.0);                           \n
        } else if (da > 0.0) {                                              \n
            FragColor = srcColor * da;                                      \n
        } else {                                                            \n
            FragColor = maskColor * (-da);                                  \n
        }                                                                   \n
    }                                                                       \n
);

const char* MASK_DARKEN_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                          \n
    uniform sampler2D uMaskTexture;                                         \n
    in vec2 vUV;                                                            \n
    out vec4 FragColor;                                                     \n
                                                                            \n
    void main()                                                             \n
    {                                                                       \n
        vec4 srcColor = texture(uSrcTexture, vUV);                          \n
        vec4 maskColor = texture(uMaskTexture, vUV);                        \n
        if (srcColor.a > 0.0) srcColor.rgb /= srcColor.a;                   \n
        float alpha = min(srcColor.a, maskColor.a);                         \n
        FragColor = vec4(srcColor.rgb * alpha, alpha);                      \n
    }                                                                       \n
);

const char* MASK_LIGHTEN_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                          \n
    uniform sampler2D uMaskTexture;                                         \n
    in vec2 vUV;                                                            \n
    out vec4 FragColor;                                                     \n
                                                                            \n
    void main()                                                             \n
    {                                                                       \n
        vec4 srcColor = texture(uSrcTexture, vUV);                          \n
        vec4 maskColor = texture(uMaskTexture, vUV);                        \n
        if (srcColor.a > 0.0) srcColor.rgb /= srcColor.a;                   \n
        float alpha = max(srcColor.a, maskColor.a);                         \n
        FragColor = vec4(srcColor.rgb * alpha, alpha);                      \n
    }                                                                       \n
);

const char* STENCIL_VERT_SHADER = TVG_COMPOSE_SHADER(
    uniform float uDepth;                                           \n
    uniform mat3 uViewMatrix;                                       \n
    layout(location = 0) in vec2 aLocation;                         \n
                                                                    \n
    void main()                                                     \n
    {                                                               \n
        vec3 pos = uViewMatrix * vec3(aLocation, 1.0);              \n
        gl_Position = vec4(pos.xy, uDepth, 1.0);                    \n
    });

const char* STENCIL_FRAG_SHADER = TVG_COMPOSE_SHADER(
    out vec4 FragColor;                                             \n
                                                                    \n
    void main()                                                     \n
    {                                                               \n
        FragColor = vec4(0.0);                                      \n
    }                                                               \n
);

const char* BLIT_VERT_SHADER = TVG_COMPOSE_SHADER(
    layout(location = 0) in vec2 aLocation;                         \n
    layout(location = 1) in vec2 aUV;                               \n
    out vec2 vUV;                                                   \n
                                                                    \n
    void main()                                                     \n
    {                                                               \n
        vUV = aUV;                                                  \n
        gl_Position = vec4(aLocation, 0.0, 1.0);                    \n
    }
);

const char* BLIT_FRAG_SHADER = TVG_COMPOSE_SHADER(
    uniform sampler2D uSrcTexture;                                  \n
    in vec2 vUV;                                                    \n
    out vec4 FragColor;                                             \n
                                                                    \n
    void main()                                                     \n
    {                                                               \n
        FragColor = texture(uSrcTexture, vUV);                      \n
    }
);

// SW parity map for blend sources:
// - Solid shape: SW calls blender(srcPremul, dst) directly.
//   Keep premultiplied source and bypass postProcess.
// - Image/Scene: SW uses blender(unpremul(src), dst), then interpolates by src alpha/opacity.
//   Keep unpremultiplied source + postProcess mix for these headers.
const char* BLEND_SHAPE_SOLID_FRAG_HEADER = R"(
layout(std140) uniform BlendRegion {
    vec4 region;
} uBlendRegion;

uniform sampler2D uDstTexture;

in vec4 vColor;
out vec4 FragColor;

vec3 One = vec3(1.0, 1.0, 1.0);
struct FragData { vec3 Sc; float Sa; float So; vec3 Dc; float Da; };
FragData d;

void getFragData() {
    vec2 uv = (gl_FragCoord.xy - uBlendRegion.region.xy) / uBlendRegion.region.zw;
    vec4 colorSrc = vColor;
    vec4 colorDst = texture(uDstTexture, uv);
    d.Sc = colorSrc.rgb * colorSrc.a;
    d.Sa = colorSrc.a;
    d.So = 1.0;
    d.Dc = colorDst.rgb;
    d.Da = colorDst.a;
}

vec4 postProcess(vec4 R) { return R; }
)";

// Gradients use W3C blending on straight colors, followed by source-over compositing.
// Da = 1 makes the shared blend functions return B(Cb, Cs) without backdrop weighting.
const char* BLEND_SHAPE_GRADIENT_FRAG_HEADER = R"(
layout(std140) uniform BlendRegion {
    vec4 region;
} uBlendRegion;

uniform sampler2D uDstTexture;

out vec4 FragColor;

vec3 One = vec3(1.0, 1.0, 1.0);
struct FragData { vec3 Sc; vec3 Dc; float Da; };
FragData d;
vec4 src, dst;

void getFragData() {
    src = gradientColor(vPos);
    vec2 uv = (gl_FragCoord.xy - uBlendRegion.region.xy) / uBlendRegion.region.zw;
    dst = texture(uDstTexture, uv);

    d.Sc = src.rgb;
    d.Dc = dst.rgb;
    if (src.a > 0.0) d.Sc /= src.a;
    if (dst.a > 0.0) d.Dc /= dst.a;
    d.Da = 1.0;
}

vec4 postProcess(vec4 R) {
    return vec4(src.rgb * (1.0 - dst.a) + R.rgb * src.a * dst.a + dst.rgb * (1.0 - src.a),
                src.a + dst.a * (1.0 - src.a));
}
)";

// GL keeps a viewport-sized dst copy, so src/dst can share vUV.
// GLES/WebGL must keep a full resolved dst copy because MSAA resolve/blit is only valid for the
// full buffer there; down-blitting into a smaller FBO would add another full copy pass. Rebuild
// dst UV from gl_FragCoord + BlendRegion instead of reusing vUV.
#if defined(THORVG_GL_TARGET_GL)
const char* BLEND_IMAGE_FRAG_HEADER = R"(
uniform sampler2D uSrcTexture;
uniform sampler2D uDstTexture;

in vec2 vUV;
out vec4 FragColor;

vec3 One = vec3(1.0, 1.0, 1.0);
struct FragData { vec3 Sc; float Sa; float So; vec3 Dc; float Da; };
FragData d;

void getFragData() {
    // get source data
    vec4 colorSrc = texture(uSrcTexture, vUV);
    vec4 colorDst = texture(uDstTexture, vUV);
    // fill fragment data
    d.Sc = colorSrc.rgb;
    d.Sa = colorSrc.a;
    d.So = 1.0;
    d.Dc = colorDst.rgb;
    d.Da = colorDst.a;
    if (d.Sa > 0.0) { d.Sc = d.Sc / d.Sa; }
}

vec4 postProcess(vec4 R) { return mix(vec4(d.Dc, d.Da), R, d.Sa * d.So); }
)";

const char* BLEND_SCENE_FRAG_HEADER = R"(
layout(std140) uniform ColorInfo {
    ivec4 params;
} uColorInfo;
uniform sampler2D uSrcTexture;
uniform sampler2D uDstTexture;

in vec2 vUV;
out vec4 FragColor;

vec3 One = vec3(1.0, 1.0, 1.0);
struct FragData { vec3 Sc; float Sa; float So; vec3 Dc; float Da; };
FragData d;

void getFragData() {
    // get source data
    vec4 colorSrc = texture(uSrcTexture, vUV);
    vec4 colorDst = texture(uDstTexture, vUV);
    // fill fragment data
    d.Sc = colorSrc.rgb;
    d.Sa = colorSrc.a;
    d.So = float(uColorInfo.params.x) / 255.0;
    d.Dc = colorDst.rgb;
    d.Da = colorDst.a;
    if (d.Sa > 0.0) {d.Sc = d.Sc / d.Sa; }
}

vec4 postProcess(vec4 R) { return mix(vec4(d.Dc, d.Da), R, d.Sa * d.So); }
)";
#else
const char* BLEND_IMAGE_FRAG_HEADER = R"(
layout(std140) uniform BlendRegion {
    vec4 region;
} uBlendRegion;

uniform sampler2D uSrcTexture;
uniform sampler2D uDstTexture;

in vec2 vUV;
out vec4 FragColor;

vec3 One = vec3(1.0, 1.0, 1.0);
struct FragData { vec3 Sc; float Sa; float So; vec3 Dc; float Da; };
FragData d;

void getFragData() {
    // get source data
    vec4 colorSrc = texture(uSrcTexture, vUV);
    vec2 uvDst = (gl_FragCoord.xy - uBlendRegion.region.xy) / uBlendRegion.region.zw;
    vec4 colorDst = texture(uDstTexture, uvDst);
    // fill fragment data
    d.Sc = colorSrc.rgb;
    d.Sa = colorSrc.a;
    d.So = 1.0;
    d.Dc = colorDst.rgb;
    d.Da = colorDst.a;
    if (d.Sa > 0.0) { d.Sc = d.Sc / d.Sa; }
}

vec4 postProcess(vec4 R) { return mix(vec4(d.Dc, d.Da), R, d.Sa * d.So); }
)";

const char* BLEND_SCENE_FRAG_HEADER = R"(
layout(std140) uniform ColorInfo {
    ivec4 params;
} uColorInfo;

layout(std140) uniform BlendRegion {
    vec4 region;
} uBlendRegion;

uniform sampler2D uSrcTexture;
uniform sampler2D uDstTexture;

in vec2 vUV;
out vec4 FragColor;

vec3 One = vec3(1.0, 1.0, 1.0);
struct FragData { vec3 Sc; float Sa; float So; vec3 Dc; float Da; };
FragData d;

void getFragData() {
    // get source data
    vec4 colorSrc = texture(uSrcTexture, vUV);
    vec2 uvDst = (gl_FragCoord.xy - uBlendRegion.region.xy) / uBlendRegion.region.zw;
    vec4 colorDst = texture(uDstTexture, uvDst);
    // fill fragment data
    d.Sc = colorSrc.rgb;
    d.Sa = colorSrc.a;
    d.So = float(uColorInfo.params.x) / 255.0;
    d.Dc = colorDst.rgb;
    d.Da = colorDst.a;
    if (d.Sa > 0.0) {d.Sc = d.Sc / d.Sa; }
}

vec4 postProcess(vec4 R) { return mix(vec4(d.Dc, d.Da), R, d.Sa * d.So); }
)";
#endif

// Keep the target luminance when clipping to avoid cancellation at black and white.
const char* BLEND_FRAG_LUM_HELPER = R"(
const vec3 LUM_W = vec3(0.3, 0.59, 0.11);

vec3 setLum(vec3 color, float l) {
    color += l - dot(color, LUM_W);
    float ll = l;
    float n = min(color.r, min(color.g, color.b));
    float x = max(color.r, max(color.g, color.b));

    if (n < 0.0) color = ll + (color - ll) * (ll / (ll - n));
    if (x > 1.0) color = ll + (color - ll) * ((1.0 - ll) / (x - ll));
    return color;
}
)";

const char* BLEND_FRAG_SAT_HELPER = R"(
float sat(vec3 color) {
    return max(color.r, max(color.g, color.b)) - min(color.r, min(color.g, color.b));
}

vec3 setSat(vec3 color, float s) {
    float n = min(color.r, min(color.g, color.b));
    float x = max(color.r, max(color.g, color.b));
    return x > n ? (color - vec3(n)) * (s / (x - n)) : vec3(0.0);
}
)";

const char* MULTIPLY_BLEND_FRAG = R"(
void main()
{
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        Rc = d.Sc * min(One, d.Dc / d.Da);
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* OVERLAY_BLEND_FRAG = R"(
void main()
{
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc.r = Dc.r < 0.5 ? min(1.0, 2.0 * d.Sc.r * Dc.r) : 1.0 - min(1.0, 2.0 * (1.0 - d.Sc.r) * (1.0 - Dc.r));
        Rc.g = Dc.g < 0.5 ? min(1.0, 2.0 * d.Sc.g * Dc.g) : 1.0 - min(1.0, 2.0 * (1.0 - d.Sc.g) * (1.0 - Dc.g));
        Rc.b = Dc.b < 0.5 ? min(1.0, 2.0 * d.Sc.b * Dc.b) : 1.0 - min(1.0, 2.0 * (1.0 - d.Sc.b) * (1.0 - Dc.b));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* DARKEN_BLEND_FRAG = R"(
void main()
{
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        Rc = min(d.Sc, min(One, d.Dc / d.Da));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* LIGHTEN_BLEND_FRAG = R"(
void main()
{
    getFragData();
    vec3 Rc = max(d.Sc, d.Dc);
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* COLOR_DODGE_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc.r = Dc.r > 0.0 ? d.Sc.r < 1.0 ? min(1.0, Dc.r / (1.0 - d.Sc.r)) : 1.0 : 0.0;
        Rc.g = Dc.g > 0.0 ? d.Sc.g < 1.0 ? min(1.0, Dc.g / (1.0 - d.Sc.g)) : 1.0 : 0.0;
        Rc.b = Dc.b > 0.0 ? d.Sc.b < 1.0 ? min(1.0, Dc.b / (1.0 - d.Sc.b)) : 1.0 : 0.0;
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* COLOR_BURN_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc.r = d.Sc.r > 0.0 ? 1.0 - min(1.0, (1.0 - Dc.r) / d.Sc.r) : Dc.r < 1.0 ? 0.0 : 1.0;
        Rc.g = d.Sc.g > 0.0 ? 1.0 - min(1.0, (1.0 - Dc.g) / d.Sc.g) : Dc.g < 1.0 ? 0.0 : 1.0;
        Rc.b = d.Sc.b > 0.0 ? 1.0 - min(1.0, (1.0 - Dc.b) / d.Sc.b) : Dc.b < 1.0 ? 0.0 : 1.0;
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* HARD_LIGHT_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc.r = d.Sc.r < 0.5 ? min(1.0, 2.0 * d.Sc.r * Dc.r) : 1.0 - min(1.0, 2.0 * (1.0 - d.Sc.r) * (1.0 - Dc.r));
        Rc.g = d.Sc.g < 0.5 ? min(1.0, 2.0 * d.Sc.g * Dc.g) : 1.0 - min(1.0, 2.0 * (1.0 - d.Sc.g) * (1.0 - Dc.g));
        Rc.b = d.Sc.b < 0.5 ? min(1.0, 2.0 * d.Sc.b * Dc.b) : 1.0 - min(1.0, 2.0 * (1.0 - d.Sc.b) * (1.0 - Dc.b));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* SOFT_LIGHT_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        vec3 Dlow = ((16.0 * Dc - 12.0) * Dc + 4.0) * Dc;
        vec3 Dhigh = sqrt(Dc);
        vec3 D = mix(Dhigh, Dlow, step(Dc, vec3(0.25)));
        vec3 low = Dc - (1.0 - 2.0 * d.Sc) * Dc * (1.0 - Dc);
        vec3 high = Dc + (2.0 * d.Sc - 1.0) * (D - Dc);
        Rc = mix(high, low, step(d.Sc, vec3(0.5)));
        Rc = clamp(Rc, vec3(0.0), One);
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* DIFFERENCE_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = abs(d.Dc - d.Sc);
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* HUE_BLEND_FRAG = R"(
void main()
{
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc = setSat(d.Sc, sat(Dc));
        Rc = setLum(Rc, dot(Dc, LUM_W));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* SATURATION_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        float s = max(d.Sc.r, max(d.Sc.g, d.Sc.b)) - min(d.Sc.r, min(d.Sc.g, d.Sc.b));
        float n = min(Dc.r, min(Dc.g, Dc.b));
        float x = max(Dc.r, max(Dc.g, Dc.b));
        Rc = vec3(0.0);
        if (x > n) Rc = (Dc - vec3(n)) * (s / (x - n));
        Rc = setLum(Rc, dot(Dc, LUM_W));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* COLOR_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc = setLum(d.Sc, dot(Dc, LUM_W));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* LUMINOSITY_BLEND_FRAG = R"(
void main() {
    getFragData();
    vec3 Rc = d.Sc;
    if (d.Da > 0.0) {
        vec3 Dc = min(One, d.Dc / d.Da);
        Rc = setLum(Dc, dot(d.Sc, LUM_W));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    FragColor = postProcess(vec4(Rc, 1.0));
}
)";

const char* EFFECT_VERTEX = R"(
layout(location = 0) in vec2 aLocation;
out vec2 vUV;

void main()
{
    vUV = aLocation * 0.5 + 0.5;
    gl_Position = vec4(aLocation, 0.0, 1.0);
}
)";

const char* GAUSSIAN_VERTICAL = R"(
uniform sampler2D uSrcTexture;
layout(std140) uniform Gaussian {
    float sigma;
    float scale;
    float extend;
    float quality;
} uGaussian;

layout(std140) uniform Viewport {
    vec4 vp;
} uViewport;

in vec2 vUV;
out vec4 FragColor;

float gaussian(float x, float sigma) {
    float exponent = -x * x / (2.0 * sigma * sigma);
    return exp(exponent) / (sqrt(2.0 * 3.141592) * sigma);
}

void main()
{
    vec2 texelSize = 1.0 / vec2(textureSize(uSrcTexture, 0));
    vec4 colorSum = vec4(0.0);
    float sigma = uGaussian.sigma * uGaussian.scale;
    float weightSum = 0.0;
    int radius = int(uGaussian.extend);
    int quality = int(uGaussian.quality);
    vec2 texelStep = vec2(0.0, texelSize.y);

    // Clamp the kernel range once so edge pixels skip taps outside the valid viewport.
    int first = max(-radius, int(ceil(uViewport.vp.y - gl_FragCoord.y)));
    int last = min(radius, int(ceil(uViewport.vp.w - gl_FragCoord.y)) - 1);
    int remainder = first % quality;
    if (remainder < 0) remainder += quality;
    if (remainder > 0) first += quality - remainder;
    vec2 coord = vUV + texelStep * float(first);
    vec2 sampleStep = texelStep * float(quality);
    for (int y = first; y <= last; y += quality) {
        float weight = gaussian(float(y), sigma);
        colorSum += texture(uSrcTexture, coord) * weight;
        weightSum += weight;
        coord += sampleStep;
    }
    FragColor = weightSum > 0.0 ? colorSum / weightSum : texture(uSrcTexture, vUV);
} 
)";

const char* GAUSSIAN_HORIZONTAL = R"(
uniform sampler2D uSrcTexture;
layout(std140) uniform Gaussian {
    float sigma;
    float scale;
    float extend;
    float quality;
} uGaussian;

layout(std140) uniform Viewport {
    vec4 vp;
} uViewport;

in vec2 vUV;
out vec4 FragColor;

float gaussian(float x, float sigma) {
    float exponent = -x * x / (2.0 * sigma * sigma);
    return exp(exponent) / (sqrt(2.0 * 3.141592) * sigma);
}

void main()
{
    vec2 texelSize = 1.0 / vec2(textureSize(uSrcTexture, 0));
    vec4 colorSum = vec4(0.0);
    float sigma = uGaussian.sigma * uGaussian.scale;
    float weightSum = 0.0;
    int radius = int(uGaussian.extend);
    int quality = int(uGaussian.quality);
    vec2 texelStep = vec2(texelSize.x, 0.0);

    // Clamp the kernel range once so edge pixels skip taps outside the valid viewport.
    int first = max(-radius, int(ceil(uViewport.vp.x - gl_FragCoord.x)));
    int last = min(radius, int(ceil(uViewport.vp.z - gl_FragCoord.x)) - 1);
    int remainder = first % quality;
    if (remainder < 0) remainder += quality;
    if (remainder > 0) first += quality - remainder;
    vec2 coord = vUV + texelStep * float(first);
    vec2 sampleStep = texelStep * float(quality);
    for (int x = first; x <= last; x += quality) {
        float weight = gaussian(float(x), sigma);
        colorSum += texture(uSrcTexture, coord) * weight;
        weightSum += weight;
        coord += sampleStep;
    }
    FragColor = weightSum > 0.0 ? colorSum / weightSum : texture(uSrcTexture, vUV);
} 
)";

const char* EFFECT_MOTIONBLUR = R"(
uniform sampler2D uSrcTexture;
layout(std140) uniform Params {
    vec2 offset;
    float samples;
} uParams;

layout(std140) uniform Viewport {
    vec4 vp;
} uViewport;

out vec4 FragColor;

void main()
{
    // The pooled texture can be larger than the compositing region.
    // Clamp sampling coordinates to the region's outermost texel centers.
    vec2 invTextureSize = 1.0 / vec2(textureSize(uSrcTexture, 0));
    vec2 maxCoord = uViewport.vp.zw - vec2(0.5);
    int samples = int(uParams.samples);
    float invSamples = 1.0 / float(samples);
    vec4 color = vec4(0.0);
    for (int i = 0; i < samples; ++i) {
        float t = (float(i) + 0.5) * invSamples - 0.5;
        vec2 p = clamp(gl_FragCoord.xy + uParams.offset * t, vec2(0.5), maxCoord);
        color += textureLod(uSrcTexture, p * invTextureSize, 0.0);
    }
    FragColor = color * invSamples;
}
)";

// clang-format off
const char* FEATHER_HORIZONTAL = TVG_COMPOSE_SHADER(
    uniform highp sampler2D uSrcTexture;
    layout(std140) uniform Params {
        vec2 size;
        vec2 widths;
        vec2 phase;
        float bias;
        float pitch;
        float upsample;
    };
    layout(location = 0) out vec4 field;
    layout(location = 1) out vec4 color;

    void main()
    {
        ivec2 p = ivec2(gl_FragCoord.xy);
        p.x = clamp(int(float(p.x) * pitch - phase.x), 0, int(size.x) - 1);
        vec4 sum = texelFetch(uSrcTexture, p, 0);
        bool inside = sum.a > 0.0;
        float cap = sum.a;
        // Only the distance to the opposite class is nonzero.
        float d = 255.0;
        float side = 0.0;
        int radius = int(ceil(widths.x));
        int limit = inside ? max(radius, int(min(255.0, ceil(widths.y + 0.5)))) : radius;
        int last = int(size.x) - 1;
        for (int i = 1; i <= limit; ++i) {
            vec4 l = texelFetch(uSrcTexture, ivec2(max(p.x - i, 0), p.y), 0);
            vec4 r = texelFetch(uSrcTexture, ivec2(min(p.x + i, last), p.y), 0);
            float a = max(l.a, r.a);
            if (d == 255.0 && (inside ? min(l.a, r.a) == 0.0 : a > 0.0)) {
                d = float(i);
                side = float(inside ? r.a < l.a : r.a > l.a);
            }
            if (i > radius) {
                if (d < 255.0) break;
                continue;
            }
            float cost = float(i * i);
            // Bound coverage with a 15 px half-weight radius for thin strokes.
            cap = max(cap, a * 225.0 / (225.0 + cost));
            float w = bias / (bias + cost);
            sum += (l + r) * (w * w);
        }
        // Store the row weight in BA alongside the direction bit. The fourth root
        // preserves faint taps and fits even 511 full samples in seven integer bits.
        vec2 dx = inside ? vec2(0.0, d) : vec2(d, 0.0);
        float weight = sqrt(sqrt(sum.a)) * 16.0;
        field = vec4(dx / 255.0, (side * 128.0 + floor(weight)) / 255.0, fract(weight));
        color = vec4(sum.rgb / max(sum.a, 1e-12), cap * (1.0 + dx.x * dx.x / 225.0));
    }
);

const char* FEATHER_VERTICAL = TVG_COMPOSE_SHADER(
    uniform highp sampler2D uSrcTexture;
    uniform highp sampler2D uBlrTexture;
    uniform highp sampler2D uDstTexture;
    layout(std140) uniform Params {
        vec2 size;
        vec2 widths;
        vec2 phase;
        float bias;
        float pitch;
        float upsample;
    };
    out vec4 FragColor;

    vec4 tint(ivec2 p, vec4 row, float cost, inout float cap)
    {
        vec4 c = texelFetch(uDstTexture, p, 0);
        float x = row.r * 255.0;
        cap = max(cap, c.a / (225.0 + x * x + cost));
        // Restore the weighted row alpha and apply the same kernel vertically.
        // The common scale cancels when the final color is normalized.
        float weight = row.b * 255.0 - (row.b > 0.5 ? 128.0 : 0.0) + row.a;
        float w = weight * weight * (bias / (bias + cost));
        return vec4(c.rgb, 1.0) * (w * w);
    }

    // Keep the original premultiplied color for existing coverage.
    vec4 cover(vec4 src, vec4 halo)
    {
        if (halo.a < src.a) return widths.y > 0.0 ? src * (halo.a / src.a) : src;
        if (widths.x == 0.0 || halo.a == 0.0) return src;
        return src + halo * (1.0 - src.a / halo.a);
    }

    vec4 resolve(vec4 src, ivec2 p, float ceiling)
    {
        vec4 c = texelFetch(uBlrTexture, p, 0);
        if (c.r == 1.0 && c.a == 0.0) return src * c.g;
        if (c.a > ceiling) return src * (ceiling / src.a);
        return cover(src, c);
    }

    // Keep the opacity of translucent interiors even when the grid straddles an edge.
    bool interior(ivec2 p, ivec2 last)
    {
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                if (texelFetch(uSrcTexture, clamp(p + ivec2(x, y), ivec2(0), last), 0).a == 0.0) return false;
            }
        }
        return true;
    }

    // Follow the faint end of a soft ramp. A thin antialiased stroke can
    // split its coverage across neighboring pixels without a filled interior.
    float coverage(ivec2 q, ivec2 inward, ivec2 last, float edge, float bound)
    {
        if (edge >= bound) return edge;
        float low = edge;
        float high = edge;
        ivec2 probe = q + 2 * inward;
        // Probe two pixels inward so the 3x3 neighborhood fits on diagonal edges.
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                ivec2 offset = ivec2(x, y);
                float alpha = texelFetch(uSrcTexture, clamp(q + offset, ivec2(0), last), 0).a;
                if (alpha > 0.0) low = min(low, alpha);
                if (alpha > high) {
                    high = alpha;
                    probe = q + 2 * offset;
                }
            }
        }
        // A single antialiasing step can reach full coverage in one texel.
        if (high >= bound && low + 0.5 / 255.0 >= 0.25 * bound) return high;
        if (high <= 0.25 * bound || interior(probe, last)) return low;
        return mix(low, bound, smoothstep(0.25 * bound, 0.5 * bound, high));
    }

    void main()
    {
        ivec2 p = ivec2(gl_FragCoord.xy);
        ivec2 last = ivec2(size) - 1;
        if (upsample > 0.0) {
            vec4 src = texelFetch(uSrcTexture, p, 0);
            // An untagged sample can be at most one cell diagonal inside the edge.
            float ceiling = 1.0;
            if (src.a > 0.0 && src.a < 1.0 && interior(p, last)) {
                float span = ceil(pitch);
                ceiling = src.a * smoothstep(-widths.x, widths.y, sqrt(2.0) * span - 0.5);
            }
            // Anchor the reduced grid at the same top-left texel as WebGPU.
            p.y = last.y - p.y;
            vec2 cell = floor((vec2(p) + phase) / pitch);
            vec2 start = max(floor(cell * pitch - phase), vec2(0.0));
            vec2 end = min(floor((cell + 1.0) * pitch - phase), vec2(last));
            vec2 t = (vec2(p) - start) / max(end - start, vec2(1.0));
            ivec2 a = ivec2(cell);
            ivec2 b = min(a + 1, ivec2(ceil((vec2(last) + phase) / pitch)));
            vec4 top = mix(resolve(src, a, ceiling), resolve(src, ivec2(b.x, a.y), ceiling), t.x);
            vec4 bottom = mix(resolve(src, ivec2(a.x, b.y), ceiling), resolve(src, b, ceiling), t.x);
            FragColor = mix(top, bottom, t.y);
            // A coarse cell may straddle a soft edge. An occupied texel has a signed
            // distance of at least -0.5, even with partial coverage.
            if (widths.y > 0.0 && FragColor.a < src.a) {
                float fade = smoothstep(-widths.x, widths.y, -0.5);
                if (FragColor.a < src.a * fade) FragColor = src * fade;
            }
            return;
        }
        bool coarse = pitch > 1.0;
        ivec2 center = clamp(ivec2(vec2(p) * pitch - phase), ivec2(0), last);
        if (coarse) center.y = last.y - center.y;
        p.y = center.y;
        vec4 src = texelFetch(uSrcTexture, center, 0);
        bool inside = src.a > 0.0;
        if ((!coarse && widths.y == 0.0 && src.a == 1.0) || (widths.x == 0.0 && !inside)) {
            FragColor = src;
            return;
        }

        // Minimize dx squared + dy squared across rows. The nearest offset also
        // identifies the source samples needed to recover subpixel coverage.
        vec4 row = texelFetch(uBlrTexture, p, 0);
        float best = (inside ? row.g : row.r) * 255.0;
        vec2 delta = vec2(row.b > 0.5 ? best : -best, 0.0);
        best *= best;
        float cap = 0.0;
        bool spread = widths.x > 0.0 && (coarse || src.a < 1.0);
        vec4 sum = spread ? tint(p, row, 0.0, cap) : src;
        // Translucent edges need the same outer search radius on both axes.
        int radius = spread ? int(ceil(widths.x)) : 0;
        int limit = inside ? max(radius, int(min(255.0, ceil(widths.y + 0.5)))) : radius;
        for (int i = 1; i <= limit; ++i) {
            float cost = float(i * i);
            if (i > radius && cost >= best) break;
            ivec2 u = ivec2(p.x, min(p.y + i, last.y));
            ivec2 v = ivec2(p.x, max(p.y - i, 0));
            vec4 l = texelFetch(uBlrTexture, u, 0);
            vec4 r = texelFetch(uBlrTexture, v, 0);
            bool up = inside ? l.g < r.g : l.r < r.r;
            float x = (inside ? min(l.g, r.g) : min(l.r, r.r)) * 255.0;
            if (cost + x * x < best) {
                best = cost + x * x;
                delta = vec2((up ? l.b : r.b) > 0.5 ? x : -x, up ? i : -i);
            }
            // Later rows cannot reach the 3x3 neighborhood of an interior pixel.
            if (i == 1 && !coarse && inside && widths.y == 0.0 && best >= 3.0) {
                FragColor = src;
                return;
            }
            if (i <= radius) {
                sum += tint(u, l, cost, cap);
                sum += tint(v, r, cost, cap);
            }
        }

        // Recover the partial coverage of the last occupied texel along the dominant axis.
        vec2 axis = abs(delta.x) > abs(delta.y) ? vec2(sign(delta.x), 0.0) : vec2(0.0, sign(delta.y));
        ivec2 q = center + ivec2(roundEven(delta)) - (inside ? ivec2(axis) : ivec2(0));
        float edge = texelFetch(uSrcTexture, clamp(q, ivec2(0), last), 0).a;
        float d = sqrt(best);
        float a = src.a;
        if (!inside || (spread && (coarse || best < 3.0))) {
            float bound = min(1.0, cap * (225.0 + (inside ? 0.0 : best)));
            a = coverage(q, ivec2(inside ? -axis : axis), last, edge, bound);
            // A diagonal boundary can put the current pixel outside the edge samples.
            if (!coarse) a = max(a, src.a);
        }
        d = (inside ? d - 0.5 : 0.5 - d) - max(0.0, 1.0 - edge / max(a, 1e-6));
        float fade = smoothstep(-widths.x, widths.y, d);
        // When the entire cell is inside, tag the fade with an impossible premultiplied
        // color. Reconstruction can then keep the original texture and opacity variations.
        float span = ceil(pitch);
        if (coarse && inside && best > 2.0 * span * span) {
            FragColor = vec4(1.0, fade, 0.0, 0.0);
            return;
        }
        vec4 halo = vec4(sum.rgb / max(sum.a, 1e-16), 1.0) * (a * fade);
        FragColor = coarse ? halo : mix(src, cover(src, halo), min(1.0, widths.x + widths.y));
    }
);

// clang-format on

const char* EFFECT_DROPSHADOW = R"(
uniform sampler2D uSrcTexture;
uniform sampler2D uBlrTexture;
layout(std140) uniform DropShadow {
    float sigma;
    float scale;
    float extend;
    float dummy0;
    vec4 color;
    vec2 offset;
} uDropShadow;

in vec2 vUV;
out vec4 FragColor;

void main()
{
    vec2 texelSize = 1.0 / vec2(textureSize(uSrcTexture, 0));
    vec2 offset = uDropShadow.offset * texelSize;
    vec4 orig = texture(uSrcTexture, vUV);
    vec4 blur = texture(uBlrTexture, vUV + offset);
    vec4 shad = uDropShadow.color * blur.a;
    FragColor = orig + shad * (1.0 - orig.a);
} 
)";

const char* EFFECT_FILL = R"(
uniform sampler2D uSrcTexture;
layout(std140) uniform Params {
    vec4 params[3];
} uParams;

in vec2 vUV;
out vec4 FragColor;

void main()
{
    vec4 orig = texture(uSrcTexture, vUV);
    vec4 fill = uParams.params[0];
    FragColor = fill * orig.a * fill.a;
} 
)";

const char* EFFECT_TINT = R"(
uniform sampler2D uSrcTexture;
layout(std140) uniform Params {
    vec4 params[3];
} uParams;

in vec2 vUV;
out vec4 FragColor;

void main()
{
    vec4 orig = texture(uSrcTexture, vUV);
    float luma = dot(orig.rgb, vec3(0.2126, 0.7152, 0.0722));
    FragColor = vec4(mix(orig.rgb, mix(uParams.params[0].rgb, uParams.params[1].rgb, luma), uParams.params[2].r) * orig.a, orig.a);
} 
)";

const char* EFFECT_TRITONE = R"(
uniform sampler2D uSrcTexture;
layout(std140) uniform Params {
    vec4 params[3];
} uParams;

in vec2 vUV;
out vec4 FragColor;

void main()
{
    vec4 orig = texture(uSrcTexture, vUV);
    float luma = dot(orig.rgb, vec3(0.2126, 0.7152, 0.0722));
    bool isBright = luma >= 0.5f;
    float t = isBright ? (luma - 0.5f) * 2.0f : luma * 2.0f;
    vec3 from = isBright ? uParams.params[1].rgb : uParams.params[0].rgb;
    vec3 to = isBright ? uParams.params[2].rgb : uParams.params[1].rgb;
    vec4 tmp = vec4(mix(from, to, t), 1.0f);

    if (uParams.params[2].a > 0.0f) tmp = mix(tmp, orig, uParams.params[2].a);
    FragColor = tmp * orig.a;
} 
)";

#undef TVG_COMPOSE_SHADER
