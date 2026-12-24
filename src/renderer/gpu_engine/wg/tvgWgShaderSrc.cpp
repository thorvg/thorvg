/*
 * Copyright (c) 2023 - 2026 ThorVG project. All rights reserved.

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

#include "tvgWgShaderSrc.h"
#include <string>

//************************************************************************
// graphics shader source: stencil
//************************************************************************

const char* cShaderSrc_Stencil = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f };

@group(0) @binding(0) var<uniform> uViewMat  : mat4x4f;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    return vec4f(0.0, 0.0, 0.0, 1.0);
}
)";

//************************************************************************
// graphics shader source: depth
//************************************************************************

const char* cShaderSrc_Depth = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f };

@group(0) @binding(0) var<uniform> uViewMat  : mat4x4f;
@group(1) @binding(0) var<uniform> uDepth : f32;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.position.z = uDepth;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    return vec4f(1.0, 0.5, 0.0, 1.0);
}
)";

//************************************************************************
// graphics shader source: solid normal blend
//************************************************************************

const char* cShaderSrc_Solid = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) color: vec4f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) color: vec4f };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.color = in.color;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let Sc = in.color;
    let So = 1.0;
    return vec4f(Sc.rgb * Sc.a * So, Sc.a * So);
}
)";

//************************************************************************
// graphics shader source: linear normal blend
//************************************************************************

const char* cShaderSrc_Linear = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position : vec4f, @location(0) vGradCoord : vec4f };
struct GradSettings  { transform: mat4x4f, coords: vec4f, focal: vec4f };
struct PaintSettings { options: vec4f, gradient: GradSettings };

// uniforms
@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerGrad : sampler;
@group(2) @binding(1) var uTextureGrad : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vGradCoord = uPaintSettings.gradient.transform * vec4f(in.position.xy, 0.0, 1.0);
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let pos = in.vGradCoord.xy;
    let st = uPaintSettings.gradient.coords.xy;
    let ed = uPaintSettings.gradient.coords.zw;
    let ba = ed - st;
    let t = dot(pos - st, ba) / dot(ba, ba);
    let Sc = textureSample(uTextureGrad, uSamplerGrad, vec2f(t, 0.5));
    let So = uPaintSettings.options.a;
    return vec4f(Sc.rgb * Sc.a * So, Sc.a * So);
}
)";

//************************************************************************
// graphics shader source: radial normal blend
//************************************************************************

const char* cShaderSrc_Radial = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position : vec4f, @location(0) vGradCoord : vec4f };
struct GradSettings  { transform: mat4x4f, coords: vec4f, focal: vec4f };
struct PaintSettings { options: vec4f, gradient: GradSettings };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerGrad : sampler;
@group(2) @binding(1) var uTextureGrad : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vGradCoord = uPaintSettings.gradient.transform * vec4f(in.position.xy, 0.0, 1.0);
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    // original data
    let d0 = in.vGradCoord.xy - uPaintSettings.gradient.coords.xy;
    let d1 = uPaintSettings.gradient.coords.xy - uPaintSettings.gradient.focal.xy;
    let r0 = uPaintSettings.gradient.coords.z;
    if (r0 == 0.0) {
        let color = textureLoad(uTextureGrad, vec2<i32>(textureDimensions(uTextureGrad)) - vec2<i32>(1), 0);
        let alpha = color.a * uPaintSettings.options.a;
        return vec4f(color.rgb * alpha, alpha);
    }
    let rd = uPaintSettings.gradient.focal.z - uPaintSettings.gradient.coords.z;
    let a = 1.0*dot(d1, d1) - 1.0*rd*rd;
    let b = 2.0*dot(d0, d1) - 2.0*r0*rd;
    let c = 1.0*dot(d0, d0) - 1.0*r0*r0;
    let d = b*b - 4*a*c;
    var t = 0.0;
    if (d >= 0) { t = min(1.0, (-b + sqrt(d))/(2*a)); }
    if ((c > 0) && (t >= 1.0)) { t = 0.0; }
    let Sc = textureSample(uTextureGrad, uSamplerGrad, vec2f(1.0 - t, 0.5));
    let So = uPaintSettings.options.a;
    return vec4f(Sc.rgb * Sc.a * So, Sc.a * So);
}
)";

//************************************************************************
// graphics shader source: conic normal blend
// Linear, radial, and conic shaders, including custom blends, all sample
// the 512 x 1 RGBA8 color maps defined by WgShaderTypeGradientData.
//************************************************************************

const char* cShaderSrc_Conic = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position : vec4f, @location(0) vGradCoord : vec4f };
struct GradSettings  { transform: mat4x4f, coords: vec4f, focal: vec4f };
struct PaintSettings { options: vec4f, gradient: GradSettings };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerGrad : sampler;
@group(2) @binding(1) var uTextureGrad : texture_2d<f32>;

const GRADIENT_SIZE: f32 = 512.0;
const INV_TAU: f32 = 0.15915494309189535;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vGradCoord = uPaintSettings.gradient.transform * vec4f(in.position.xy, 0.0, 1.0);
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let pos = in.vGradCoord.xy;
    let width = fwidth(pos.y);
    var Sc: vec4f;
    if (pos.x >= 0.0 && abs(pos.y) < 0.5 * width) {
        let first = textureLoad(uTextureGrad, vec2<i32>(0, 0), 0);
        let last = textureLoad(uTextureGrad, vec2<i32>(i32(GRADIENT_SIZE) - 1, 0), 0);
        let coverage = pos.y / width + 0.5;
        // Mix coverage after premultiplication so transparent stops cannot tint the seam.
        Sc = mix(vec4f(last.rgb * last.a, last.a), vec4f(first.rgb * first.a, first.a), coverage);
    } else {
        let t = fract(atan2(pos.y, pos.x) * INV_TAU);
        let u = (t * (GRADIENT_SIZE - 1.0) + 0.5) / GRADIENT_SIZE;
        // Explicit LOD avoids an anisotropic footprint across the wrapped seam coordinate.
        let color = textureSampleLevel(uTextureGrad, uSamplerGrad, vec2f(u, 0.5), 0.0);
        Sc = vec4f(color.rgb * color.a, color.a);
    }
    let So = uPaintSettings.options.a;
    return Sc * So;
}
)";

//************************************************************************
// graphics shader source: image normal blend
//************************************************************************

const char* cShaderSrc_Image = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vTexCoord: vec2f };
struct PaintSettings { options: vec4f };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSampler     : sampler;
@group(2) @binding(1) var uTextureView : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vTexCoord = in.texCoord;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    var Sc: vec4f = textureSample(uTextureView, uSampler, in.vTexCoord.xy);
    let So: f32 = uPaintSettings.options.a;
    return vec4f(Sc.rgb * So, Sc.a * So);
};
)";

//************************************************************************
// graphics shader source: scene normal blend
//************************************************************************

const char* cShaderSrc_Scene = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vTexCoord: vec2f };

@group(0) @binding(0) var uSamplerSrc : sampler;
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(1) @binding(0) var<uniform> So : f32;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    out.position = vec4f(in.position.xy, 0.0, 1.0);
    out.vTexCoord = in.texCoord;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let Sc = textureSample(uTextureSrc, uSamplerSrc, in.vTexCoord.xy);
    return vec4f(Sc.rgb * So, Sc.a * So);
};
)";

//************************************************************************
// graphics shader source: custom shaders
//************************************************************************

const char* cShaderSrc_Solid_Blend = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) color: vec4f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vColor: vec4f };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(1) var uTextureDst : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vColor = in.color;
    return out;
}

struct FragData { Sc: vec3f, Sa: f32, So: f32, Dc: vec3f, Da: f32 };
fn getFragData(in: VertexOutput) -> FragData {
    // get source data
    let colorSrc = in.vColor;
    let colorDst = textureLoad(uTextureDst, vec2i(in.position.xy), 0);
    // fill fragment data
    var data: FragData;
    data.Sc = colorSrc.rgb;
    data.Sa = colorSrc.a;
    data.So = 1.0;
    data.Dc = colorDst.rgb;
    data.Da = colorDst.a;
    data.Sc = data.Sa * data.So * data.Sc;
    data.Sa = data.Sa * data.So;
    return data;
};

fn postProcess(d: FragData, R: vec4f) -> vec4f { return R; };
)";

const char* cShaderSrc_Linear_Blend = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vGradCoord : vec4f };
struct GradSettings  { transform: mat4x4f, coords: vec4f, focal: vec4f };
struct PaintSettings { options: vec4f, gradient: GradSettings };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerGrad : sampler;
@group(2) @binding(1) var uTextureGrad : texture_2d<f32>;
@group(3) @binding(1) var uTextureDst : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vGradCoord = uPaintSettings.gradient.transform * vec4f(in.position.xy, 0.0, 1.0);
    return out;
}

fn getGradientColor(in: VertexOutput) -> vec4f {
    // get source data
    let pos = in.vGradCoord.xy;
    let st = uPaintSettings.gradient.coords.xy;
    let ed = uPaintSettings.gradient.coords.zw;
    let ba = ed - st;
    let t = dot(pos - st, ba) / dot(ba, ba);
    return textureSample(uTextureGrad, uSamplerGrad, vec2f(t, 0.5));
}
)";

const char* cShaderSrc_Radial_Blend = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vGradCoord : vec4f };
struct GradSettings  { transform: mat4x4f, coords: vec4f, focal: vec4f };
struct PaintSettings { options: vec4f, gradient: GradSettings };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerGrad : sampler;
@group(2) @binding(1) var uTextureGrad : texture_2d<f32>;
@group(3) @binding(1) var uTextureDst : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vGradCoord = uPaintSettings.gradient.transform * vec4f(in.position.xy, 0.0, 1.0);
    return out;
}

fn getGradientColor(in: VertexOutput) -> vec4f {
    let d0 = in.vGradCoord.xy - uPaintSettings.gradient.coords.xy;
    let d1 = uPaintSettings.gradient.coords.xy - uPaintSettings.gradient.focal.xy;
    let r0 = uPaintSettings.gradient.coords.z;
    if (r0 == 0.0) { return textureLoad(uTextureGrad, vec2<i32>(textureDimensions(uTextureGrad)) - vec2<i32>(1), 0); }
    let rd = uPaintSettings.gradient.focal.z - uPaintSettings.gradient.coords.z;
    let a = 1.0*dot(d1, d1) - 1.0*rd*rd;
    let b = 2.0*dot(d0, d1) - 2.0*r0*rd;
    let c = 1.0*dot(d0, d0) - 1.0*r0*r0;
    let d = b*b - 4*a*c;
    var t = 0.0;
    if (d >= 0) { t = min(1.0, (-b + sqrt(d))/(2*a)); }
    if ((c > 0) && (t >= 1.0)) { t = 0.0; }
    return textureSample(uTextureGrad, uSamplerGrad, vec2f(1.0 - t, 0.5));
}
)";

const char* cShaderSrc_Conic_Blend = R"(
struct VertexInput { @location(0) position: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vGradCoord : vec4f };
struct GradSettings  { transform: mat4x4f, coords: vec4f, focal: vec4f };
struct PaintSettings { options: vec4f, gradient: GradSettings };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerGrad : sampler;
@group(2) @binding(1) var uTextureGrad : texture_2d<f32>;
@group(3) @binding(1) var uTextureDst : texture_2d<f32>;

const GRADIENT_SIZE: f32 = 512.0;
const INV_TAU: f32 = 0.15915494309189535;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vGradCoord = uPaintSettings.gradient.transform * vec4f(in.position.xy, 0.0, 1.0);
    return out;
}

fn getGradientColor(in: VertexOutput) -> vec4f {
    let pos = in.vGradCoord.xy;
    let width = fwidth(pos.y);
    if (pos.x >= 0.0 && abs(pos.y) < 0.5 * width) {
        let first = textureLoad(uTextureGrad, vec2<i32>(0, 0), 0);
        let last = textureLoad(uTextureGrad, vec2<i32>(i32(GRADIENT_SIZE) - 1, 0), 0);
        let coverage = pos.y / width + 0.5;
        // Mix coverage after premultiplication so transparent stops cannot tint the seam.
        let color = mix(vec4f(last.rgb * last.a, last.a), vec4f(first.rgb * first.a, first.a), coverage);
        return vec4f(color.rgb / select(color.a, 1.0, color.a == 0.0), color.a);
    }
    let t = fract(atan2(pos.y, pos.x) * INV_TAU);
    let u = (t * (GRADIENT_SIZE - 1.0) + 0.5) / GRADIENT_SIZE;
    // Explicit LOD avoids an anisotropic footprint across the wrapped seam coordinate.
    return textureSampleLevel(uTextureGrad, uSamplerGrad, vec2f(u, 0.5), 0.0);
}
)";

const char* cShaderSrc_Gradient_Blend = R"(
fn getFragData(in: VertexOutput) -> FragData {
    let colorSrc = getGradientColor(in);
    let colorDst = textureLoad(uTextureDst, vec2i(in.position.xy), 0);
    var data: FragData;
    data.Sc = colorSrc.rgb;
    data.Sa = colorSrc.a * uPaintSettings.options.a;
    data.Dc = colorDst.rgb / select(colorDst.a, 1.0, colorDst.a == 0.0);
    data.Da = 1.0;
    data.backdrop = colorDst;
    return data;
}
)";

// W3C blending uses straight colors. Da = 1 evaluates only the blend function;
// postProcess applies source-over with the original premultiplied backdrop.
const char* cShaderSrc_BlendSourceOver = R"(
struct FragData { Sc: vec3f, Sa: f32, Dc: vec3f, Da: f32, backdrop: vec4f };
fn postProcess(d: FragData, R: vec4f) -> vec4f {
    let Da = d.backdrop.a;
    return vec4f(mix(d.Sc, R.rgb, Da) * d.Sa + d.backdrop.rgb * (1.0 - d.Sa), d.Sa + Da * (1.0 - d.Sa));
}
)";

const char* cShaderSrc_Image_Blend = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f, @location(2) adjust: vec4f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vTexCoord : vec2f };
struct PaintSettings { options: vec4f };

@group(0) @binding(0) var<uniform> uViewMat : mat4x4f;
@group(1) @binding(0) var<uniform> uPaintSettings : PaintSettings;
@group(2) @binding(0) var uSamplerSrc : sampler;
@group(2) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(3) @binding(1) var uTextureDst : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    let pos = uViewMat * vec4f(in.position.xy, 0.0, 1.0);
    out.position = vec4f(pos.xy * in.adjust.xy + in.adjust.zw * pos.w, pos.zw);
    out.vTexCoord = in.texCoord;
    return out;
}

struct FragData { Sc: vec3f, Sa: f32, So: f32, Dc: vec3f, Da: f32 };
fn getFragData(in: VertexOutput) -> FragData {
    // get source data
    let colorSrc = textureSample(uTextureSrc, uSamplerSrc, in.vTexCoord.xy);
    let colorDst = textureLoad(uTextureDst, vec2i(in.position.xy), 0);
    // fill fragment data
    var data: FragData;
    data.Sc = colorSrc.rgb;
    data.Sa = colorSrc.a;
    data.So = uPaintSettings.options.a;
    data.Dc = colorDst.rgb;
    data.Da = colorDst.a;
    data.Sc = data.Sc * data.So;
    data.Sa = data.Sa * data.So;
    return data;
};

fn postProcess(d: FragData, R: vec4f) -> vec4f { return mix(vec4(d.Dc, d.Da), R, d.Sa); };
)";

const char* cShaderSrc_Scene_Blend = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) vTexCoord: vec2f };

@group(0) @binding(0) var uSamplerSrc : sampler;
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(1) @binding(1) var uTextureDst : texture_2d<f32>;
@group(2) @binding(0) var<uniform> So : f32;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    out.position = vec4f(in.position.xy, 0.0, 1.0);
    out.vTexCoord = in.texCoord;
    return out;
}

struct FragData { Sc: vec3f, Sa: f32, So: f32, Dc: vec3f, Da: f32 };
fn getFragData(in: VertexOutput) -> FragData {
    // get source data
    let colorSrc = textureSample(uTextureSrc, uSamplerSrc, in.vTexCoord.xy);
    let colorDst = textureLoad(uTextureDst, vec2i(in.position.xy), 0);
    // fill fragment data
    var data: FragData;
    data.Sc = min(vec3f(1.0, 1.0, 1.0), colorSrc.rgb / select(colorSrc.a, 1.0, (colorSrc.a == 0.0) || (colorSrc.a == 1.0)));
    data.Sa = colorSrc.a;
    data.Dc = colorDst.rgb;
    data.Da = colorDst.a;
    return data;
};

fn postProcess(d: FragData, R: vec4f) -> vec4f { return mix(vec4(d.Dc, d.Da), R, d.Sa * So); };
)";

// Keep the target luminance when clipping to avoid cancellation at black and white.
const char* cShaderSrc_BlendFuncs = R"(
const One = vec3f(1.0, 1.0, 1.0);

const LUM_W = vec3f(0.3, 0.59, 0.11);

fn setLum(colorIn: vec3f, l: f32) -> vec3f {
    var color = colorIn + vec3f(l - dot(colorIn, LUM_W));
    let ll = l;
    let n = min(color.r, min(color.g, color.b));
    let x = max(color.r, max(color.g, color.b));

    if (n < 0.0) {
        color = vec3f(ll) + (color - vec3f(ll)) * (ll / (ll - n));
    }
    if (x > 1.0) {
        color = vec3f(ll) + (color - vec3f(ll)) * ((1.0 - ll) / (x - ll));
    }
    return color;
};

fn sat(color: vec3f) -> f32 {
    return max(color.r, max(color.g, color.b)) - min(color.r, min(color.g, color.b));
};

fn setSat(colorIn: vec3f, s: f32) -> vec3f {
    let n = min(colorIn.r, min(colorIn.g, colorIn.b));
    let x = max(colorIn.r, max(colorIn.g, colorIn.b));
    if (x > n) { return (colorIn - vec3f(n)) * (s / (x - n)); }
    return vec3f(0.0);
};

@fragment
fn fs_main_Normal(in: VertexOutput) -> @location(0) vec4f {
    // used as debug blend method
    return vec4f(1.0, 0.0, 0.0, 1.0);
}

@fragment
fn fs_main_Multiply(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        Rc = d.Sc * min(One, d.Dc / d.Da);
        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}



@fragment
fn fs_main_Overlay(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        Rc.r = select(1.0 - min(1.0, 2 * (1 - d.Sc.r) * (1 - Dc.r)), min(1.0, 2 * d.Sc.r * Dc.r), (Dc.r < 0.5));
        Rc.g = select(1.0 - min(1.0, 2 * (1 - d.Sc.g) * (1 - Dc.g)), min(1.0, 2 * d.Sc.g * Dc.g), (Dc.g < 0.5));
        Rc.b = select(1.0 - min(1.0, 2 * (1 - d.Sc.b) * (1 - Dc.b)), min(1.0, 2 * d.Sc.b * Dc.b), (Dc.b < 0.5));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_Darken(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        Rc = min(d.Sc, min(One, d.Dc / d.Da));
        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_Lighten(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    let Rc = max(d.Sc, d.Dc);
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_ColorDodge(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        let denom = select(One, One - d.Sc, d.Sc < One);
        Rc.r = select(0.0, select(1.0, min(1.0, Dc.r / denom.r), d.Sc.r < 1.0), Dc.r > 0.0);
        Rc.g = select(0.0, select(1.0, min(1.0, Dc.g / denom.g), d.Sc.g < 1.0), Dc.g > 0.0);
        Rc.b = select(0.0, select(1.0, min(1.0, Dc.b / denom.b), d.Sc.b < 1.0), Dc.b > 0.0);
        Rc = mix(d.Sc, Rc, d.Da);
    }
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_ColorBurn(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        let denom = select(One, d.Sc, d.Sc > vec3f(0.0));
        Rc.r = select(select(1.0, 0.0, Dc.r < 1), 1.0 - min(1.0, (1.0 - Dc.r) / denom.r), d.Sc.r > 0);
        Rc.g = select(select(1.0, 0.0, Dc.g < 1), 1.0 - min(1.0, (1.0 - Dc.g) / denom.g), d.Sc.g > 0);
        Rc.b = select(select(1.0, 0.0, Dc.b < 1), 1.0 - min(1.0, (1.0 - Dc.b) / denom.b), d.Sc.b > 0);
        Rc = mix(d.Sc, Rc, d.Da);
    }
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_HardLight(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        Rc.r = select(1.0 - min(1.0, 2 * (1 - d.Sc.r) * (1 - Dc.r)), min(1.0, 2 * d.Sc.r * Dc.r), (d.Sc.r < 0.5));
        Rc.g = select(1.0 - min(1.0, 2 * (1 - d.Sc.g) * (1 - Dc.g)), min(1.0, 2 * d.Sc.g * Dc.g), (d.Sc.g < 0.5));
        Rc.b = select(1.0 - min(1.0, 2 * (1 - d.Sc.b) * (1 - Dc.b)), min(1.0, 2 * d.Sc.b * Dc.b), (d.Sc.b < 0.5));
        Rc = mix(d.Sc, Rc, d.Da);
    }
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_SoftLight(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        let Dlow = ((16.0 * Dc - 12.0) * Dc + 4.0) * Dc;
        let Dhigh = sqrt(Dc);
        let D = select(Dhigh, Dlow, Dc <= vec3f(0.25));
        let low = Dc - (1.0 - 2.0 * d.Sc) * Dc * (1.0 - Dc);
        let high = Dc + (2.0 * d.Sc - 1.0) * (D - Dc);
        Rc = select(high, low, d.Sc <= vec3f(0.5));
        Rc = clamp(Rc, vec3f(0.0), One);
        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_Difference(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    let Rc = abs(d.Dc - d.Sc);
    return postProcess(d, vec4f(Rc, 1.0));
}


@fragment
fn fs_main_Hue(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        Rc = setSat(d.Sc, sat(Dc));
        Rc = setLum(Rc, dot(Dc, LUM_W));
        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_Saturation(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        let s = max(d.Sc.r, max(d.Sc.g, d.Sc.b)) - min(d.Sc.r, min(d.Sc.g, d.Sc.b));
        let n = min(Dc.r, min(Dc.g, Dc.b));
        let x = max(Dc.r, max(Dc.g, Dc.b));
        Rc = vec3f(0.0);
        if (x > n) {
            Rc = (Dc - vec3f(n)) * (s / (x - n));
        }
        Rc = setLum(Rc, dot(Dc, LUM_W));

        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_Color(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        Rc = setLum(d.Sc, dot(Dc, LUM_W));

        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}

@fragment
fn fs_main_Luminosity(in: VertexOutput) -> @location(0) vec4f {
    let d: FragData = getFragData(in);
    var Rc = d.Sc;
    if (d.Da > 0.0) {
        let Dc = min(One, d.Dc / d.Da);
        Rc = setLum(Dc, dot(d.Sc, LUM_W));

        Rc = mix(d.Sc, Rc, d.Da);
    };
    return postProcess(d, vec4f(Rc, 1.0));
}

)";

//************************************************************************
// graphics shader source: scene compose
//************************************************************************

const char* cShaderSrc_Scene_Compose = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f, @location(3) maskCoord: vec2f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) texCoord: vec2f, @location(1) maskCoord: vec2f };

@group(0) @binding(0) var uSamplerSrc : sampler;
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(1) @binding(0) var uSamplerMsk : sampler;
@group(1) @binding(1) var uTextureMsk : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    out.position = vec4f(in.position.xy, 0.0, 1.0);
    out.texCoord = in.texCoord;
    out.maskCoord = in.maskCoord;
    return out;
}

fn readMask(coord: vec2f) -> vec4f {
    let color = textureSample(uTextureMsk, uSamplerMsk, coord);
    return select(vec4f(0.0), color, all(coord >= vec2f(0.0)) && all(coord < vec2f(1.0)));
}

@fragment
fn fs_main_None(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    return vec4f(src);
};

@fragment
fn fs_main_ClipPath(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src * msk.a);
};

@fragment
fn fs_main_AlphaMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src * msk.a);
};

@fragment
fn fs_main_InvAlphaMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src * (1.0 - msk.a));
};

@fragment
fn fs_main_LumaMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    let luma: f32 = dot(msk.rgb, vec3f(0.2125, 0.7154, 0.0721));
    return vec4f(src * luma);
};

@fragment
fn fs_main_InvLumaMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    let luma: f32 = dot(msk.rgb, vec3f(0.2125, 0.7154, 0.0721));
    return vec4f(src * (1.0 - luma));
};

@fragment
fn fs_main_AddMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src.rgb, src.a + msk.a * (1.0 - src.a));
};

@fragment
fn fs_main_SubtractMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src.rgb, src.a * (1.0 - msk.a));
};

@fragment
fn fs_main_IntersectMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src.rgb, src.a * msk.a);
};

@fragment
fn fs_main_DifferenceMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src.rgb, src.a * (1.0 - msk.a) + msk.a * (1.0 - src.a));
};

@fragment
fn fs_main_LightenMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src.rgb, max(src.a, msk.a));
};

@fragment
fn fs_main_DarkenMask(in: VertexOutput) -> @location(0) vec4f {
    let src: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let msk: vec4f = readMask(in.maskCoord);
    return vec4f(src.rgb, min(src.a, msk.a));
};
)";

//************************************************************************
// graphics shader source: texture blit
//************************************************************************

const char* cShaderSrc_Blit = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) texCoord: vec2f };

@group(0) @binding(0) var uSamplerSrc : sampler;
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    out.position = vec4f(in.position.xy, 0.0, 1.0);
    out.texCoord = in.texCoord;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    return textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
};

@fragment
fn fs_main_unpremultiplied(in: VertexOutput) -> @location(0) vec4f {
    let src = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    if (src.a <= 0.0) {
        return vec4f(0.0);
    }
    return vec4f(clamp(src.rgb / src.a, vec3f(0.0), vec3f(1.0)), src.a);
};
)";

//************************************************************************
// shader source: effects
//************************************************************************

// clang-format off
// Strip comments and indentation from the embedded shader. WGSL structs contain commas.
#define TVG_COMPOSE_SHADER(...) #__VA_ARGS__

const char* cShaderSrc_Feather = TVG_COMPOSE_SHADER(
    struct Params {
        size: vec2f,
        widths: vec2f,
        phase: vec2f,
        bias: f32,
        pitch: f32,
    }
    @group(0) @binding(1) var field: texture_2d<f32>;
    @group(1) @binding(1) var color: texture_2d<f32>;
    @group(2) @binding(0) var<uniform> params: Params;
    @group(3) @binding(1) var source: texture_2d<f32>;

    @vertex
    fn vs_main(@builtin(vertex_index) id: u32) -> @builtin(position) vec4f {
        let p = vec2f(f32(id & 1u), f32(id >> 1u));
        return vec4f(p * 4.0 - 1.0, 0.0, 1.0);
    }

    struct Row {
        @location(0) field: vec4f,
        @location(1) color: vec4f,
    }

    @fragment
    fn fs_feather_horz(@builtin(position) pos: vec4f) -> Row {
        let p = vec2i(clamp(i32(floor(pos.x) * params.pitch - params.phase.x), 0, i32(params.size.x) - 1), i32(pos.y));
        var sum = textureLoad(source, p, 0);
        let inside = sum.a > 0.0;
        var cap = sum.a;
        // Only the distance to the opposite class is nonzero.
        var d = 255.0;
        var side = 0.0;
        let widths = params.widths;
        let radius = i32(ceil(widths.x));
        let limit = select(radius, max(radius, i32(min(255.0, ceil(widths.y + 0.5)))), inside);
        let last = i32(params.size.x) - 1;
        for (var i = 1; i <= limit; i++) {
            let l = textureLoad(source, vec2i(max(p.x - i, 0), p.y), 0);
            let r = textureLoad(source, vec2i(min(p.x + i, last), p.y), 0);
            let a = max(l.a, r.a);
            if (d == 255.0 && select(a > 0.0, min(l.a, r.a) == 0.0, inside)) {
                d = f32(i);
                side = f32(select(r.a > l.a, r.a < l.a, inside));
            }
            if (i > radius) {
                if (d < 255.0) { break; }
                continue;
            }
            let cost = f32(i * i);
            // Bound coverage with a 15 px half-weight radius for thin strokes.
            cap = max(cap, a * 225.0 / (225.0 + cost));
            let w = params.bias / (params.bias + cost);
            sum += (l + r) * (w * w);
        }
        // Store the row weight in BA alongside the direction bit. The fourth root
        // preserves faint taps and fits even 511 full samples in seven integer bits.
        let dx = select(vec2f(d, 0.0), vec2f(0.0, d), inside);
        let weight = sqrt(sqrt(sum.a)) * 16.0;
        return Row(vec4f(dx / 255.0, (side * 128.0 + floor(weight)) / 255.0, fract(weight)),
                   vec4f(sum.rgb / max(sum.a, 1e-12), cap * (1.0 + dx.x * dx.x / 225.0)));
    }

    fn tint(p: vec2i, row: vec4f, cost: f32, cap: ptr<function, f32>) -> vec4f {
        let c = textureLoad(color, p, 0);
        let x = row.r * 255.0;
        *cap = max(*cap, c.a / (225.0 + x * x + cost));
        // Restore the weighted row alpha and apply the same kernel vertically.
        // The common scale cancels when the final color is normalized.
        let weight = row.b * 255.0 - select(0.0, 128.0, row.b > 0.5) + row.a;
        let w = weight * weight * (params.bias / (params.bias + cost));
        return vec4f(c.rgb, 1.0) * (w * w);
    }

    // Keep the original premultiplied color for existing coverage.
    fn cover(src: vec4f, halo: vec4f) -> vec4f {
        if (halo.a < src.a) { return select(src, src * (halo.a / src.a), params.widths.y > 0.0); }
        if (params.widths.x == 0.0 || halo.a == 0.0) { return src; }
        return src + halo * (1.0 - src.a / halo.a);
    }

    // Follow the faint end of a soft ramp. A thin antialiased stroke can
    // split its coverage across neighboring pixels without a filled interior.
    fn coverage(q: vec2i, inward: vec2i, last: vec2i, edge: f32, bound: f32) -> f32 {
        if (edge >= bound) { return edge; }
        var low = edge;
        var high = edge;
        var probe = q + 2 * inward;
        // Probe two pixels inward so the 3x3 neighborhood fits on diagonal edges.
        for (var y = -1; y <= 1; y++) {
            for (var x = -1; x <= 1; x++) {
                let offset = vec2i(x, y);
                let alpha = textureLoad(source, clamp(q + offset, vec2i(0), last), 0).a;
                if (alpha > 0.0) { low = min(low, alpha); }
                if (alpha > high) {
                    high = alpha;
                    probe = q + 2 * offset;
                }
            }
        }
        // A single antialiasing step can reach full coverage in one texel.
        if (high >= bound && low + 0.5 / 255.0 >= 0.25 * bound) { return high; }
        if (high <= 0.25 * bound || interior(probe)) { return low; }
        return mix(low, bound, smoothstep(0.25 * bound, 0.5 * bound, high));
    }

    @fragment
    fn fs_feather_vert(@builtin(position) pos: vec4f) -> @location(0) vec4f {
        let widths = params.widths;
        let coarse = params.pitch > 1.0;
        let center = clamp(vec2i(floor(pos.xy) * params.pitch - params.phase), vec2i(0), vec2i(params.size) - 1);
        let p = vec2i(i32(pos.x), center.y);
        let last = vec2i(params.size) - 1;
        let src = textureLoad(source, center, 0);
        let inside = src.a > 0.0;
        if ((!coarse && widths.y == 0.0 && src.a == 1.0) || (widths.x == 0.0 && !inside)) { return src; }

        // Minimize dx squared + dy squared across rows. The nearest offset also
        // identifies the source samples needed to recover subpixel coverage.
        let row = textureLoad(field, p, 0);
        var best = select(row.r, row.g, inside) * 255.0;
        var delta = vec2f(select(-best, best, row.b > 0.5), 0.0);
        best *= best;
        var cap = 0.0;
        let spread = widths.x > 0.0 && (coarse || src.a < 1.0);
        var sum = src;
        if (spread) { sum = tint(p, row, 0.0, &cap); }
        // Translucent edges need the same outer search radius on both axes.
        let radius = select(0, i32(ceil(widths.x)), spread);
        let limit = select(radius, max(radius, i32(min(255.0, ceil(widths.y + 0.5)))), inside);
        for (var i = 1; i <= limit; i++) {
            let cost = f32(i * i);
            if (i > radius && cost >= best) { break; }
            let u = vec2i(p.x, max(p.y - i, 0));
            let v = vec2i(p.x, min(p.y + i, last.y));
            let l = textureLoad(field, u, 0);
            let r = textureLoad(field, v, 0);
            let up = select(l.r < r.r, l.g < r.g, inside);
            let x = select(min(l.r, r.r), min(l.g, r.g), inside) * 255.0;
            if (cost + x * x < best) {
                best = cost + x * x;
                delta = vec2f(select(-x, x, select(r.b, l.b, up) > 0.5), f32(select(i, -i, up)));
            }
            // Later rows cannot reach the 3x3 neighborhood of an interior pixel.
            if (i == 1 && !coarse && inside && widths.y == 0.0 && best >= 3.0) { return src; }
            if (i <= radius) {
                sum += tint(u, l, cost, &cap);
                sum += tint(v, r, cost, &cap);
            }
        }

        // Recover the partial coverage of the last occupied texel along the dominant axis.
        let axis = select(vec2i(0, i32(sign(delta.y))), vec2i(i32(sign(delta.x)), 0), abs(delta.x) > abs(delta.y));
        let q = center + vec2i(round(delta)) - select(vec2i(0), axis, inside);
        let edge = textureLoad(source, clamp(q, vec2i(0), last), 0).a;
        var d = sqrt(best);
        var a = src.a;
        if (!inside || (spread && (coarse || best < 3.0))) {
            let bound = min(1.0, cap * (225.0 + select(best, 0.0, inside)));
            a = coverage(q, select(axis, -axis, inside), last, edge, bound);
            // A diagonal boundary can put the current pixel outside the edge samples.
            if (!coarse) { a = max(a, src.a); }
        }
        d = select(0.5 - d, d - 0.5, inside) - max(0.0, 1.0 - edge / max(a, 1e-6));
        let fade = smoothstep(-widths.x, widths.y, d);
        // When the entire cell is inside, tag the fade with an impossible premultiplied
        // color. Reconstruction can then keep the original texture and opacity variations.
        let span = ceil(params.pitch);
        if (coarse && inside && best > 2.0 * span * span) { return vec4f(1.0, fade, 0.0, 0.0); }
        let halo = vec4f(sum.rgb / max(sum.a, 1e-16), 1.0) * (a * fade);
        if (coarse) { return halo; }
        return mix(src, cover(src, halo), min(1.0, widths.x + widths.y));
    }

    fn resolve(src: vec4f, p: vec2i, ceiling: f32) -> vec4f {
        let c = textureLoad(field, p, 0);
        if (c.r == 1.0 && c.a == 0.0) { return src * c.g; }
        if (c.a > ceiling) { return src * (ceiling / src.a); }
        return cover(src, c);
    }

    // Keep the opacity of translucent interiors even when the grid straddles an edge.
    fn interior(p: vec2i) -> bool {
        let last = vec2i(params.size) - 1;
        for (var y = -1; y <= 1; y++) {
            for (var x = -1; x <= 1; x++) {
                if (textureLoad(source, clamp(p + vec2i(x, y), vec2i(0), last), 0).a == 0.0) { return false; }
            }
        }
        return true;
    }

    @fragment
    fn fs_feather_up(@builtin(position) pos: vec4f) -> @location(0) vec4f {
        let p = floor(pos.xy);
        let src = textureLoad(source, vec2i(p), 0);
        // An untagged sample can be at most one cell diagonal inside the edge.
        var ceiling = 1.0;
        if (src.a > 0.0 && src.a < 1.0 && interior(vec2i(p))) {
            let span = ceil(params.pitch);
            ceiling = src.a * smoothstep(-params.widths.x, params.widths.y, sqrt(2.0) * span - 0.5);
        }
        let cell = floor((p + params.phase) / params.pitch);
        let start = max(floor(cell * params.pitch - params.phase), vec2f(0.0));
        let end = min(floor((cell + 1.0) * params.pitch - params.phase), params.size - 1.0);
        let t = (p - start) / max(end - start, vec2f(1.0));
        let a = vec2i(cell);
        let b = min(a + 1, vec2i(ceil((params.size - 1.0 + params.phase) / params.pitch)));
        let top = mix(resolve(src, a, ceiling), resolve(src, vec2i(b.x, a.y), ceiling), t.x);
        let bottom = mix(resolve(src, vec2i(a.x, b.y), ceiling), resolve(src, b, ceiling), t.x);
        let result = mix(top, bottom, t.y);
        // A coarse cell may straddle a soft edge. An occupied texel has a signed
        // distance of at least -0.5, even with partial coverage.
        if (params.widths.y > 0.0 && result.a < src.a) {
            let fade = smoothstep(-params.widths.x, params.widths.y, -0.5);
            if (result.a < src.a * fade) { return src * fade; }
        }
        return result;
    }
);

#undef TVG_COMPOSE_SHADER
// clang-format on

const char* cShaderSrc_Shadow = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) texCoord: vec2f };

@group(0) @binding(0) var uSamplerSrc : sampler;
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(1) @binding(0) var uSamplerSdw : sampler;
@group(1) @binding(1) var uTextureSdw : texture_2d<f32>;
@group(2) @binding(0) var<uniform> settings: array<vec4f, 3>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    out.position = vec4f(in.position.xy, 0.0, 1.0);
    out.texCoord = in.texCoord;
    return out;
}

@fragment
fn fs_main_shadow(in: VertexOutput) -> @location(0) vec4f {
    let texelSize: vec2f = 1.0 / vec2f(textureDimensions(uTextureSrc));
    let offset: vec2f = settings[2].xy * texelSize;
    let orig: vec4f = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let blur: vec4f = textureSample(uTextureSdw, uSamplerSdw, in.texCoord.xy - offset);
    let shad: vec4f = settings[1] * blur.a;
    return orig + shad * (1.0 - orig.a);
};
)";

const char* cShaderSrc_Effects = R"(
struct VertexInput { @location(0) position: vec2f, @location(1) texCoord: vec2f };
struct VertexOutput { @builtin(position) position: vec4f, @location(0) texCoord: vec2f };

@group(0) @binding(0) var uSamplerSrc : sampler;
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(1) @binding(0) var<uniform> settings: array<vec4f, 3>;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    out.position = vec4f(in.position.xy, 0.0, 1.0);
    out.texCoord = in.texCoord;
    return out;
}

fn gaussian(x: f32, sigma: f32) -> f32 {
    let exponent: f32 = -x * x / (2.0 * sigma * sigma);
    return exp(exponent) * 0.39894f / sigma;
}

@fragment
fn fs_main_vert(in: VertexOutput) -> @location(0) vec4f {
    let texelSize: vec2f = 1.0 / vec2f(textureDimensions(uTextureSrc));
    var colorSum: vec4f = vec4(0.0);
    let sigma: f32 = settings[0].x * settings[0].y;
    var weightSum: f32 = 0.0;
    let radius: i32 = i32(settings[0].z);

    for (var y: i32 = -radius; y <= radius; y++) {
        let offset: vec2f = vec2f(0.0, f32(y) * texelSize.y);
        let coord = in.texCoord.xy + offset;
        let weight: f32 = select(0.0, gaussian(f32(y), sigma), saturate(coord.y) == coord.y);
        colorSum += textureSample(uTextureSrc, uSamplerSrc, coord) * weight;
        weightSum += weight;
    }

    return colorSum / weightSum;
};

@fragment
fn fs_main_horz(in: VertexOutput) -> @location(0) vec4f {
    let texelSize: vec2f = 1.0 / vec2f(textureDimensions(uTextureSrc));
    var colorSum: vec4f = vec4(0.0);
    let sigma: f32 = settings[0].x * settings[0].y;
    var weightSum: f32 = 0.0;
    let radius: i32 = i32(settings[0].z);

    for (var y: i32 = -radius; y <= radius; y++) {
        let offset: vec2f = vec2f(f32(y) * texelSize.x, 0.0);
        let coord = in.texCoord.xy + offset;
        let weight: f32 = select(0.0, gaussian(f32(y), sigma), saturate(coord.x) == coord.x);
        colorSum += textureSample(uTextureSrc, uSamplerSrc, coord) * weight;
        weightSum += weight;
    }

    return colorSum / weightSum;
};

@fragment
fn fs_main_motion(in: VertexOutput) -> @location(0) vec4f {
    // Clamp sampling coordinates to the region's outermost texel centers.
    let invTextureSize = 1.0 / vec2f(textureDimensions(uTextureSrc));
    let minCoord = settings[1].xy + vec2f(0.5);
    let maxCoord = settings[1].xy + settings[1].zw - vec2f(0.5);
    let samples = i32(settings[0].z);
    let invSamples = 1.0 / f32(samples);
    var color = vec4f(0.0);
    for (var i: i32 = 0; i < samples; i++) {
        let t = (f32(i) + 0.5) * invSamples - 0.5;
        let p = clamp(in.texCoord / invTextureSize + settings[0].xy * t, minCoord, maxCoord);
        color += textureSampleLevel(uTextureSrc, uSamplerSrc, p * invTextureSize, 0.0);
    }
    return color * invSamples;
};

@fragment
fn fs_main_fill(in: VertexOutput) -> @location(0) vec4f {
    let orig = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let fill = settings[0];
    return fill * orig.a * fill.a;
};

@fragment
fn fs_main_tint(in: VertexOutput) -> @location(0) vec4f {
    let orig = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let luma: f32 = dot(orig.rgb, vec3f(0.2126, 0.7152, 0.0722));
    return vec4f(mix(orig.rgb, mix(settings[0].rgb, settings[1].rgb, luma), settings[2].r) * orig.a, orig.a);
};

@fragment
fn fs_main_tritone(in: VertexOutput) -> @location(0) vec4f {
    let orig = textureSample(uTextureSrc, uSamplerSrc, in.texCoord.xy);
    let luma: f32 = dot(orig.rgb, vec3f(0.2126, 0.7152, 0.0722));
    let isBright: bool = luma >= 0.5f;
    let t = select(luma * 2.0f, (luma - 0.5) * 2.0f, isBright);
    let frm: vec3f = select(settings[0].rgb, settings[1].rgb, isBright);
    let to:  vec3f = select(settings[1].rgb, settings[2].rgb, isBright);
    var tmp: vec4f = vec4f(mix(frm, to, t), 1.0f);

    if (settings[2].a > 0.0f) { tmp = mix(tmp, orig, settings[2].a); }
    return tmp * orig.a;
};
)";

// compute shaders
const char* cShaderSrc_Texture_Preprocess = R"(
@group(0) @binding(1) var uTextureSrc : texture_2d<f32>;
@group(1) @binding(0) var uTextureDst : texture_storage_2d<rgba8unorm, write>;

@compute @workgroup_size(16, 16, 1)
fn cs_main_premult_bgr(@builtin(global_invocation_id) gid: vec3<u32>) {
    let size = textureDimensions(uTextureSrc);
    if (gid.x >= size.x || gid.y >= size.y) { return; }
    let pos = vec2<i32>(gid.xy);
    let Sc = textureLoad(uTextureSrc, pos, 0);
    textureStore(uTextureDst, pos, vec4f(Sc.bgr * Sc.a, Sc.a));
}

@compute @workgroup_size(16, 16, 1)
fn cs_main_premult(@builtin(global_invocation_id) gid: vec3<u32>) {
    let size = textureDimensions(uTextureSrc);
    if (gid.x >= size.x || gid.y >= size.y) { return; }
    let pos = vec2<i32>(gid.xy);
    let Sc = textureLoad(uTextureSrc, pos, 0);
    textureStore(uTextureDst, pos, vec4f(Sc.rgb * Sc.a, Sc.a));
}
)";
