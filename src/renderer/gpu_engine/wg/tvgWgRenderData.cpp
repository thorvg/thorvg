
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

#include <cassert>
#include <cmath>
#include <algorithm>
#include "tvgCommon.h"
#include "tvgMath.h"
#include "tvgWgTessellator.h"
#include "tvgGpuCommon.h"
#include "tvgGpuTessellator.h"
#include "tvgWgTextureMgr.h"
#include "tvgWgShaderTypes.h"
#include "tvgWgRenderData.h"

//***********************************************************************
// WgGradientTexture
//***********************************************************************

bool WgGradientTexture::update(WgContext& context, const Fill* fill, FillSpread& currentSpread)
{
    // compute gradient data
    WgShaderTypeGradientData gradientData;
    auto opaque = gradientData.update(fill);
    // allocate new texture handle
    auto bytesPerRow = WG_TEXTURE_GRADIENT_SIZE * sizeof(uint32_t);
    bool texHandleChanged = context.allocateTexture(texture, WG_TEXTURE_GRADIENT_SIZE, 1, WGPUTextureFormat_RGBA8Unorm, gradientData.data, bytesPerRow, bytesPerRow);
    // update texture view if texture handle was changed
    if (texHandleChanged) {
        context.releaseTextureView(textureView);
        textureView = context.createTextureView(texture);
    }
    // get sampler by spread type. Conic gradients always use repeat to filter
    // across the first/last ramp texels at their seam.
    auto spread = fill->type() == Type::ConicGradient ? FillSpread::Repeat : fill->spread();
    if (texHandleChanged || currentSpread != spread) {
        auto sampler = context.samplerLinearClamp;
        if (spread == FillSpread::Reflect) sampler = context.samplerLinearMirror;
        if (spread == FillSpread::Repeat) sampler = context.samplerLinearRepeat;
        // update bind group
        context.layouts.releaseBindGroup(bindGroup);
        bindGroup = context.layouts.createBindGroupTexSampled(sampler, textureView);
        currentSpread = spread;
    }
    return opaque;
};

void WgGradientTexture::release(WgContext& context)
{
    context.layouts.releaseBindGroup(bindGroup);
    context.releaseTextureView(textureView);
    context.releaseTexture(texture);
};

//***********************************************************************
// WgRenderSettings
//***********************************************************************

uint8_t WgRenderSettings::update(tvg::ColorSpace cs, uint8_t opacity)
{
    auto effectiveOpacity = static_cast<uint8_t>(opacity * opacityMultiplier);
    settings.options.update(cs, effectiveOpacity);
    return effectiveOpacity;
}

void WgRenderSettings::update(WgContext& context, const Fill* fill, const Matrix* transform, bool updateColorRamp)
{
    settings.gradient.update(fill, transform);
    if (updateColorRamp) opaque = gradientData.update(context, fill, spread);
    if (fill->type() == Type::LinearGradient)
        fillType = WgRenderSettingsType::Linear;
    else if (fill->type() == Type::RadialGradient)
        fillType = WgRenderSettingsType::Radial;
    else if (fill->type() == Type::ConicGradient)
        fillType = WgRenderSettingsType::Conic;
};


void WgRenderSettings::release(WgContext& context)
{
    gradientData.release(context);
};

//***********************************************************************
// WgPaint
//***********************************************************************

void WgPaint::assign(const Array<RenderData>& clips)
{
    // trick: RenderData == WgPaint*, just copy it.
    this->clips = *((Array<WgPaint*>*)&clips);
}

RenderRegion WgPaint::clippedBounds(Part part)
{
    BBox bbox;
    if (part == Image) {
        auto& v = static_cast<WgImage*>(this)->vertices;
        bbox = {tvg::min(tvg::min(v[0], v[1]), tvg::min(v[2], v[3])), tvg::max(tvg::max(v[0], v[1]), tvg::max(v[2], v[3]))};
    } else {
        auto shape = static_cast<WgShape*>(this);
        if (part == Stroke) return RenderRegion::intersect(shape->stroke.bounds, viewport);
        bbox = part == Fill && shape->convex ? shape->shape.bbox : shape->bbox;
    }

    if (!std::isfinite(bbox.min.x) || !std::isfinite(bbox.min.y) || !std::isfinite(bbox.max.x) || !std::isfinite(bbox.max.y)) return {};

    // Clip before rounding so even very large coordinates fit in int32_t.
    auto xMin = std::max<double>(double(bbox.min.x), viewport.xMin);
    auto yMin = std::max<double>(double(bbox.min.y), viewport.yMin);
    auto xMax = std::min<double>(double(bbox.max.x), viewport.xMax);
    auto yMax = std::min<double>(double(bbox.max.y), viewport.yMax);
    if (xMax <= xMin || yMax <= yMin) return {};
    return {int32_t(floor(xMin)), int32_t(floor(yMin)), int32_t(ceil(xMax)), int32_t(ceil(yMax))};
}

//***********************************************************************
// WgShape
//***********************************************************************

bool WgShape::directStroke(BlendMethod blend) const
{
    if (blend != BlendMethod::Normal) return false;
    auto solid = stroke.setting.fillType == WgRenderSettingsType::Solid;
    return strokeOverlapFree || (stroke.solid.opacity == 255 && (solid ? stroke.solid.color.a == 255 : stroke.setting.opaque));
}

void WgShape::expand(const BBox& bbox)
{
    this->bbox.min = tvg::min(this->bbox.min, bbox.min);
    this->bbox.max = tvg::max(this->bbox.max, bbox.max);
}

void WgShape::update(const Matrix& transform, const RenderRegion& vport, ColorSpace cs, uint8_t opacity)
{
    this->transform = transform;
    viewport = vport;
    fillRule = rshape->rule;
    colorSpace = cs;
    this->opacity = opacity;
    shape.setting.valid = rshape->fill || (rshape->color.a && opacity);
    stroke.setting.valid = rshape->strk && (rshape->strk->fill || (rshape->strk->color.a && opacity));
}

void WgShape::updateOpacity()
{
    shape.solid.opacity = shape.setting.update(colorSpace, opacity);
    stroke.solid.opacity = stroke.setting.update(colorSpace, opacity);
}

void WgShape::run(TVG_UNUSED unsigned tid)
{
    reset();  // Optimize: bad idea to reset meshes always. it could re-use the meshes if there haven't been any path changes.

    convex = false;
    strokeFirst = rshape->strokeFirst();
    shape.setting.opacityMultiplier = 1.0f;
    stroke.setting.opacityMultiplier = 1.0f;

    // optimize path
    auto& optPath = RenderPath::scratch();
    RenderPath optStrokePath;
    auto optimized = gpuOptimize(*rshape, transform, optPath, optStrokePath);
    auto strokeWidth = rshape->strokeWidth();

    auto updatePath = geometryFlags & (RenderUpdateFlag::Transform | RenderUpdateFlag::Path);

    // update fill shapes
    if (updatePath || (geometryFlags & (RenderUpdateFlag::Color | RenderUpdateFlag::Gradient))) {
        if (optimized == GpuOptimizeResult::SkipFill) {
            // Too-thin fills are suppressed instead of going through thin fallback.
            shape.mesh.clear();
        } else {
            BBox bbox;
            // Drawable thin fills are tessellated as a minimal-width stroke.
            if (optimized == GpuOptimizeResult::Thin && tvg::zero(strokeWidth)) {
                WgStroker stroker(&shape.mesh, MIN_WG_STROKE_WIDTH, StrokeCap::Butt, StrokeJoin::Bevel);
                stroker.run(optPath, true);
                bbox = stroker.getBBox();
                shape.setting.opacityMultiplier = MIN_WG_STROKE_ALPHA;
            } else {
                auto result = gpuTessellateFill(optPath, shape.mesh.vbuffer, shape.mesh.ibuffer);
                convex = result.convex;
                bbox = result.bbox;
            }
            if (shape.mesh.ibuffer.empty()) {
                shape.mesh.clear();
            } else {
                shape.bbox = bbox;
                expand(bbox);
            }
        }
    }
    // update strokes shapes
    if (rshape->strk) {
        auto qualityScale = scaling(transform);
        auto strokeWidthWorld = strokeWidth * qualityScale;
        if (!std::isfinite(strokeWidthWorld)) strokeWidthWorld = strokeWidth;
        if (!std::isfinite(strokeWidthWorld)) strokeWidthWorld = 0.0f;
        if (!std::isfinite(qualityScale) || tvg::zero(qualityScale)) qualityScale = 1.0f;

        //run stroking only if it's valid
        if (!tvg::zero(strokeWidthWorld)) {
            WgStroker stroker(&stroke.mesh, strokeWidth, rshape->strokeCap(), rshape->strokeJoin(), rshape->strokeMiterlimit(), qualityScale);
            auto& dashed = RenderPath::scratch();
            if (gpuStrokeDash(*rshape, dashed, nullptr)) stroker.run(dashed);
            else stroker.run(optStrokePath);
            strokeOverlapFree = stroker.overlapFree;
            stroke.setting.opacityMultiplier = 1.0f;
            if (stroke.mesh.ibuffer.empty()) {
                stroke.mesh.clear();
            } else {
                auto bbox = stroker.getBBox();
                stroke.bbox = bbox;
                stroke.bboxMesh.bbox(bbox.min, bbox.max);
                stroke.bounds = gpuTransformBounds(stroker.bounds(), transform);
                expand({{(float)stroke.bounds.xMin, (float)stroke.bounds.yMin}, {(float)stroke.bounds.xMax, (float)stroke.bounds.yMax}});
            }
        }
    }
    // update shapes bbox (with empty path handling)
    if (shape.mesh.vbuffer.empty() && stroke.mesh.vbuffer.empty()) bbox = {{0, 0}, {0, 0}};
    bboxMesh.bbox(bbox.min, bbox.max);
    updateOpacity();
}

void WgShape::reset()
{
    stroke.mesh.clear();
    stroke.bboxMesh.clear();
    stroke.bbox.init();
    shape.mesh.clear();
    shape.bbox.init();
    bboxMesh.clear();
    bbox.init();
}

void WgShape::release(WgContext& context)
{
    reset();
    stroke.setting.release(context);
    shape.setting.release(context);
}

//***********************************************************************
// WgImage
//***********************************************************************

const uint32_t WgImage::indices[6] = {0, 1, 2, 0, 2, 3};

void WgImage::update(const RenderSurface* surface, const Matrix& transform)
{
    auto w = float(surface->w);
    auto h = float(surface->h);
    vertices[0] = Point{0.0f, 0.0f} * transform;
    vertices[1] = Point{w, 0.0f} * transform;
    vertices[2] = Point{w, h} * transform;
    vertices[3] = Point{0.0f, h} * transform;
}

void WgImage::setup(WGPUTexture texture, WGPUBindGroup bindGroup, const RenderSurface* surface, FilterMethod filter, uint16_t stamp)
{
    this->texture = texture;
    this->bindGroup = bindGroup;
    this->surface = texture ? surface : nullptr;
    this->filter = filter;
    this->stamp = texture ? stamp : 0;
}

void WgImage::release(WgTextureMgr& textures, WgContext& context)
{
    if (texture && stamp == textures.stamp) textures.release(context, surface, filter, texture);
    reset();
}

void WgImage::reset()
{
    this->texture = nullptr;
    this->bindGroup = nullptr;
    this->surface = nullptr;
    this->filter = FilterMethod::Bilinear;
    this->stamp = 0;
}

void WgImage::release(WgContext&)
{
    clips.clear();
    reset();
}

//***********************************************************************
// WgRenderEffect
//***********************************************************************

void WgRenderEffect::update(WgContext& context, WgShaderTypeEffectParams& params)
{
    if (context.allocateBufferUniform(bufferParams, &params.params, sizeof(params.params))) {
        context.layouts.releaseBindGroup(bindGroupParams);
        bindGroupParams = context.layouts.createBindGroupBuffer1Un(bufferParams);
    }
}

void WgRenderEffect::update(WgContext& context, RenderEffectGaussianBlur* gaussian, const Matrix& transform)
{
    WgShaderTypeEffectParams params;
    if (!params.update(gaussian, transform)) return;
    update(context, params);
    extend = params.extend;
}

void WgRenderEffect::update(WgContext& context, RenderEffectDropShadow* dropShadow, const Matrix& transform)
{
    WgShaderTypeEffectParams params;
    if (!params.update(dropShadow, transform)) return;
    update(context, params);
    extend = params.extend;
    offset = params.offset;
}

void WgRenderEffect::update(WgContext& context, RenderEffectFill* fill)
{
    WgShaderTypeEffectParams params;
    if (!params.update(fill)) return;
    update(context, params);
}

void WgRenderEffect::update(WgContext& context, RenderEffectTint* tint)
{
    WgShaderTypeEffectParams params;
    if (!params.update(tint)) return;
    update(context, params);
}

void WgRenderEffect::update(WgContext& context, RenderEffectTritone* tritone)
{
    WgShaderTypeEffectParams params;
    if (!params.update(tritone)) return;
    update(context, params);
}

void WgRenderEffect::update(WgContext& context, RenderEffectMotionBlur* motion, const Matrix& transform)
{
    WgShaderTypeEffectParams params;
    if (!params.update(motion, transform)) return;
    update(context, params);
    offset = params.offset;
}

void WgRenderEffect::release(WgContext& context)
{
    context.releaseBuffer(bufferParams);
    context.layouts.releaseBindGroup(bindGroupParams);
}

//***********************************************************************
// WgRenderEffectPool
//***********************************************************************

WgRenderEffect* WgRenderEffectPool::allocate(WgContext& context)
{
    WgRenderEffect* rdata{};
    if (mPool.count > 0) {
        rdata = mPool.pick();
    } else {
        rdata = new WgRenderEffect();
        mList.push(rdata);
    }
    return rdata;
}

void WgRenderEffectPool::free(WgContext& context, WgRenderEffect* rdata)
{
    if (rdata) mPool.push(rdata);
}

void WgRenderEffectPool::release(WgContext& context)
{
    for (auto& p : mList) {
        p->release(context);
        delete (p);
    }
    mPool.clear();
    mList.clear();
}

//***********************************************************************
// WgStageBufferGeometry
//***********************************************************************

void WgStageBufferUniformBase::flush(WgContext& context, WGPUBuffer& buffer, const void* data, uint64_t reserved, uint32_t count, uint64_t stride)
{
    // Reserve GPU storage for growth, but upload only initialized elements.
    if (context.allocateBufferUniform(buffer, data, reserved, uint64_t(count) * stride)) releaseBindGroups(context);

    for (uint32_t i = bbuffer.count; i < count; ++i)
        bbuffer.push(context.layouts.createBindGroupBuffer1Un(buffer, i * stride, stride));
}

void WgStageBufferUniformBase::releaseBindGroups(WgContext& context)
{
    for (auto& p : bbuffer)
        context.layouts.releaseBindGroup(p);
    bbuffer.clear();
}

void WgStageBufferGeometry::append(WgMesh* mesh)
{
    if (mesh->invalid()) return;
    mesh->voffset = gpuPush(vbuffer, mesh->vbuffer.data, mesh->vbuffer.count * sizeof(Point));
    if (!mesh->tbuffer.empty()) mesh->toffset = gpuPush(vbuffer, mesh->tbuffer.data, mesh->tbuffer.count * sizeof(Point));
    mesh->ioffset = gpuPush(ibuffer, mesh->ibuffer.data, mesh->ibuffer.count * sizeof(uint32_t));
}

void WgStageBufferGeometry::appendImages(WgImage* const* images, uint32_t count, WgGeometryRange& range)
{
    range.vertexCount = count * 4;
    range.indexCount = count * 6;
    auto vertices = static_cast<Point*>(gpuReserve(vbuffer, range.vertexCount * (sizeof(Point) + sizeof(RenderColor)), range.vertexOffset));
    auto indices = static_cast<uint32_t*>(gpuReserve(ibuffer, range.indexCount * sizeof(uint32_t), range.indexOffset));
    auto uv = reinterpret_cast<RenderColor*>(vertices + range.vertexCount);
    for (uint32_t i = 0; i < count; ++i) {
        auto base = i * 4;
        auto image = images[i];
        memcpy(vertices + base, image->vertices, sizeof(image->vertices));
        *uv++ = {0, 0, 0, image->opacity};
        *uv++ = {255, 0, 0, image->opacity};
        *uv++ = {255, 255, 0, image->opacity};
        *uv++ = {0, 255, 0, image->opacity};
        for (auto index : WgImage::indices)
            *indices++ = base + index;
    }
}

void WgStageBufferGeometry::release(WgContext& context)
{
    context.releaseBuffer(vbuffer_gpu);
    context.releaseBuffer(ibuffer_gpu);
}


void WgStageBufferGeometry::clear()
{
    vbuffer.clear();
    ibuffer.clear();
}


void WgStageBufferGeometry::flush(WgContext& context) 
{
    context.allocateBufferVertex(vbuffer_gpu, vbuffer.data, vbuffer.count);
    context.allocateBufferIndex(ibuffer_gpu, (uint32_t *)ibuffer.data, ibuffer.count);
}

//***********************************************************************
// WgStageBufferSolidColor
//***********************************************************************

void WgStageBufferSolidColor::release(WgContext& context)
{
    context.releaseBuffer(vbuffer_gpu);
}

void WgStageBufferSolidColor::clear()
{
    vbuffer.clear();
}

RenderColor* WgStageBufferSolidColor::reserve(uint32_t count, size_t& offset)
{
    if (vbuffer.reserved - vbuffer.count < count) vbuffer.grow(std::max(count, vbuffer.reserved));
    offset = vbuffer.count * sizeof(RenderColor);
    auto colors = vbuffer.data + vbuffer.count;
    vbuffer.count += count;
    return colors;
}

void WgStageBufferSolidColor::flush(WgContext& context)
{
    if (vbuffer.count > 0) context.allocateBufferVertex(vbuffer_gpu, vbuffer.data, vbuffer.count * sizeof(RenderColor));
}
