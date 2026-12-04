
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

//***********************************************************************
// WgShape
//***********************************************************************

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
                auto strokeBounds = gpuTransformBounds(stroker.bounds(), transform);
                expand({{(float)strokeBounds.xMin, (float)strokeBounds.yMin}, {(float)strokeBounds.xMax, (float)strokeBounds.yMax}});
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

static bool _clipBounds(const BBox& bbox, const RenderRegion& viewport, RenderRegion& bounds)
{
    if (viewport.invalid()) return false;
    if (!std::isfinite(bbox.min.x) || !std::isfinite(bbox.min.y) || !std::isfinite(bbox.max.x) || !std::isfinite(bbox.max.y)) return false;

    const auto minX = tvg::clamp(static_cast<double>(bbox.min.x), static_cast<double>(viewport.xMin), static_cast<double>(viewport.xMax));
    const auto minY = tvg::clamp(static_cast<double>(bbox.min.y), static_cast<double>(viewport.yMin), static_cast<double>(viewport.yMax));
    const auto maxX = tvg::clamp(static_cast<double>(bbox.max.x), static_cast<double>(viewport.xMin), static_cast<double>(viewport.xMax));
    const auto maxY = tvg::clamp(static_cast<double>(bbox.max.y), static_cast<double>(viewport.yMin), static_cast<double>(viewport.yMax));
    if (maxX <= minX || maxY <= minY) return false;

    bounds = {static_cast<int32_t>(std::floor(minX)), static_cast<int32_t>(std::floor(minY)), static_cast<int32_t>(std::ceil(maxX)), static_cast<int32_t>(std::ceil(maxY))};
    return true;
}

void WgShape::release(WgContext& context)
{
    reset();
    stroke.setting.release(context);
    shape.setting.release(context);
}

bool WgShape::clippedBounds(RenderRegion& bounds) const
{
    return _clipBounds(bbox, viewport, bounds);
}

//***********************************************************************
// WgImage
//***********************************************************************

void WgImage::update(const RenderSurface* surface, const Matrix& transform)
{
    mesh.imageBox(surface->w, surface->h, transform);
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

void WgImage::release(WgContext& context)
{
    clips.clear();
    setting.release(context);
    reset();
}

bool WgImage::clippedBounds(RenderRegion& bounds) const
{
    if (mesh.vbuffer.empty()) return false;

    BBox bbox = {mesh.vbuffer[0], mesh.vbuffer[0]};
    for (uint32_t i = 1; i < mesh.vbuffer.count; ++i) {
        bbox.min = tvg::min(bbox.min, mesh.vbuffer[i]);
        bbox.max = tvg::max(bbox.max, mesh.vbuffer[i]);
    }
    return _clipBounds(bbox, viewport, bounds);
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

void WgStageBufferGeometry::append(WgMesh* meshData)
{
    assert(meshData);
    uint32_t vsize = meshData->vbuffer.count * sizeof(meshData->vbuffer[0]);
    uint32_t tsize = meshData->tbuffer.count * sizeof(meshData->tbuffer[0]);
    uint32_t isize = meshData->ibuffer.count * sizeof(meshData->ibuffer[0]);
    // append vertex data
    if (vbuffer.reserved < vbuffer.count + vsize)
        vbuffer.grow(std::max(vsize, vbuffer.reserved));
    if (meshData->vbuffer.count > 0) {
        meshData->voffset = vbuffer.count;
        memcpy(vbuffer.data + vbuffer.count, meshData->vbuffer.data, vsize);
        vbuffer.count += vsize;
    }
    // append tex coords data
    if (vbuffer.reserved < vbuffer.count + tsize)
        vbuffer.grow(std::max(tsize, vbuffer.reserved));
    if (meshData->tbuffer.count > 0) {
        meshData->toffset = vbuffer.count;
        memcpy(vbuffer.data + vbuffer.count, meshData->tbuffer.data, tsize);
        vbuffer.count += tsize;
    }
    // append index data
    if (ibuffer.reserved < ibuffer.count + isize)
        ibuffer.grow(std::max(isize, ibuffer.reserved));
    if (meshData->ibuffer.count > 0) {
        meshData->ioffset = ibuffer.count;
        memcpy(ibuffer.data + ibuffer.count, meshData->ibuffer.data, isize);
        ibuffer.count += isize;
    }
}

void WgStageBufferGeometry::append(WgShape* renderShape)
{
    append(&renderShape->shape.mesh);
    append(&renderShape->stroke.mesh);
    append(&renderShape->stroke.bboxMesh);
    append(&renderShape->bboxMesh);
}

void WgStageBufferGeometry::append(WgImage* renderPicture)
{
    append(&renderPicture->mesh);
}

void WgStageBufferGeometry::appendSolidBatch(const Array<WgShape*>& renderShapes, WgStageBufferSolidColor& colors, WgSolidBatchRange& range)
{
    appendBatch(renderShapes, range, false);
    if (colors.vbuffer.reserved < colors.vbuffer.count + range.vertexCount)
        colors.vbuffer.grow(std::max(range.vertexCount, colors.vbuffer.reserved));
    range.colorOffset = colors.vbuffer.count * sizeof(RenderColor);

    for (auto& shape : renderShapes) {
        const auto& mesh = shape->shape.mesh;
        colors.appendRepeated(shape->shape.solid.packedColor(), mesh.vbuffer.count);
    }
}

void WgStageBufferGeometry::appendBatch(const Array<WgShape*>& renderShapes, WgGeometryRange& range, bool cover)
{
    assert(renderShapes.count > 1);

    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
    for (auto& p : renderShapes) {
        const auto& mesh = cover ? p->bboxMesh : p->shape.mesh;
        vertexCount += mesh.vbuffer.count;
        indexCount += mesh.ibuffer.count;
    }

    const uint32_t vertexBytes = vertexCount * sizeof(Point);
    const uint32_t indexBytes = indexCount * sizeof(uint32_t);

    if (vbuffer.reserved < vbuffer.count + vertexBytes)
        vbuffer.grow(std::max(vertexBytes, vbuffer.reserved));
    if (ibuffer.reserved < ibuffer.count + indexBytes)
        ibuffer.grow(std::max(indexBytes, ibuffer.reserved));

    range.vertexOffset = vbuffer.count;
    range.indexOffset = ibuffer.count;
    range.vertexCount = vertexCount;
    range.indexCount = indexCount;

    uint32_t baseVertex = 0;
    auto vertexDst = vbuffer.data + vbuffer.count;
    auto indexDst = ibuffer.data + ibuffer.count;
    for (auto& p : renderShapes) {
        const auto& mesh = cover ? p->bboxMesh : p->shape.mesh;
        const uint32_t meshVertexBytes = mesh.vbuffer.count * sizeof(Point);
        memcpy(vertexDst, mesh.vbuffer.data, meshVertexBytes);
        vertexDst += meshVertexBytes;

        for (uint32_t i = 0; i < mesh.ibuffer.count; ++i) {
            const auto index = mesh.ibuffer[i] + baseVertex;
            memcpy(indexDst, &index, sizeof(index));
            indexDst += sizeof(index);
        }

        baseVertex += mesh.vbuffer.count;
    }
    vbuffer.count += vertexBytes;
    ibuffer.count += indexBytes;
}

void WgStageBufferGeometry::appendStencilBatch(const Array<WgShape*>& renderShapes, WgStencilBatchRange& range)
{
    appendBatch(renderShapes, range.stencil, false);
    appendBatch(renderShapes, range.cover, true);
}

void WgStageBufferGeometry::appendImageBatch(const Array<WgImage*>& renderImages, WgImageBatchRange& range)
{
    assert(renderImages.count > 1);

    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
    for (auto& p : renderImages) {
        const auto& mesh = p->mesh;
        assert(mesh.vbuffer.count == mesh.tbuffer.count);
        vertexCount += mesh.vbuffer.count;
        indexCount += mesh.ibuffer.count;
    }

    const uint32_t vertexBytes = vertexCount * sizeof(Point);
    const uint32_t indexBytes = indexCount * sizeof(uint32_t);

    if (vbuffer.reserved < vbuffer.count + vertexBytes * 2)
        vbuffer.grow(std::max(vertexBytes * 2, vbuffer.reserved));
    if (ibuffer.reserved < ibuffer.count + indexBytes)
        ibuffer.grow(std::max(indexBytes, ibuffer.reserved));

    range.vertexOffset = vbuffer.count;
    range.texCoordOffset = vbuffer.count + vertexBytes;
    range.indexOffset = ibuffer.count;
    range.vertexCount = vertexCount;
    range.indexCount = indexCount;

    uint32_t baseVertex = 0;
    auto vertexDst = vbuffer.data + range.vertexOffset;
    auto texCoordDst = vbuffer.data + range.texCoordOffset;
    auto indexDst = ibuffer.data + range.indexOffset;
    for (auto& p : renderImages) {
        const auto& mesh = p->mesh;
        const uint32_t meshVertexBytes = mesh.vbuffer.count * sizeof(Point);
        memcpy(vertexDst, mesh.vbuffer.data, meshVertexBytes);
        memcpy(texCoordDst, mesh.tbuffer.data, meshVertexBytes);
        vertexDst += meshVertexBytes;
        texCoordDst += meshVertexBytes;

        for (uint32_t i = 0; i < mesh.ibuffer.count; ++i) {
            const auto index = mesh.ibuffer[i] + baseVertex;
            memcpy(indexDst, &index, sizeof(index));
            indexDst += sizeof(index);
        }

        baseVertex += mesh.vbuffer.count;
    }
    vbuffer.count += vertexBytes * 2;
    ibuffer.count += indexBytes;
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

void WgStageBufferSolidColor::appendRepeated(const RenderColor& value, uint32_t count)
{
    if (vbuffer.reserved < vbuffer.count + count) {
        vbuffer.grow(std::max(count, vbuffer.reserved));
    }
    auto dst = vbuffer.data + vbuffer.count;
    for (uint32_t i = 0; i < count; ++i) {
        dst[i] = value;
    }
    vbuffer.count += count;
}

void WgStageBufferSolidColor::flush(WgContext& context)
{
    if (vbuffer.count > 0) context.allocateBufferVertex(vbuffer_gpu, vbuffer.data, vbuffer.count * sizeof(RenderColor));
}
