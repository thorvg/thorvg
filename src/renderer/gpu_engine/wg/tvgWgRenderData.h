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

#ifndef _TVG_WG_RENDER_DATA_H_
#define _TVG_WG_RENDER_DATA_H_

#include "tvgWgMesh.h"
#include "tvgTaskScheduler.h"
#include "tvgWgShaderTypes.h"

struct WgTextureMgr;
struct WgStageBufferSolidColor;

struct WgGradientTexture
{
    WGPUTexture texture{};
    WGPUTextureView textureView{};
    WGPUBindGroup bindGroup{};

    bool update(WgContext& context, const Fill* fill, FillSpread& currentSpread);
    void release(WgContext& context);
};

enum class WgRenderSettingsType { None = 0, Solid = 1, Linear = 2, Radial = 3, Conic = 4 };

static_assert(sizeof(RenderColor) == 4, "Solid color vertex data must remain tightly packed RGBA8");

struct WgSolidFill
{
    uint32_t colorIdx;
    RenderColor color;
    uint8_t opacity;

    RenderColor packedColor() const
    {
        return {color.r, color.g, color.b, MULTIPLY(color.a, opacity)};
    }
};

struct WgRenderSettings
{
    uint32_t bindGroupIdx;
    WgShaderTypePaintSettings settings;
    WgGradientTexture gradientData;
    WgRenderSettingsType fillType{};
    float opacityMultiplier = 1.0f;
    bool valid = false;
    bool opaque;
    FillSpread spread{};  // cached here to use existing tail padding

    uint8_t update(tvg::ColorSpace cs, uint8_t opacity);
    void update(WgContext& context, const Fill* fill, const Matrix* transform, bool updateColorRamp);
    void release(WgContext& context);
};

struct WgPaint
{
    RenderRegion viewport;
    Array<WgPaint*> clips;
    Matrix transform;

    virtual ~WgPaint(){};
    virtual void release(WgContext& context) = 0;
    virtual RenderRegion region() = 0;
    virtual Type type() { return Type::Undefined; };
    void assign(const Array<RenderData>& clips);
};

struct WgShape : WgPaint, Task
{
    struct
    {
        WgRenderSettings setting;
        WgSolidFill solid;
        WgMesh mesh;
        BBox bbox;
    } shape;

    struct
    {
        WgRenderSettings setting;
        WgSolidFill solid;
        WgMesh mesh;
        WgMesh bboxMesh;
        BBox bbox;
    } stroke;

    const RenderShape* rshape;
    WgMesh bboxMesh;
    BBox bbox;
    uint32_t strokeViewMatIdx;
    RenderUpdateFlag geometryFlags;
    FillRule fillRule;
    ColorSpace colorSpace;
    uint8_t opacity;
    bool convex;
    bool strokeFirst;
    bool strokeOverlapFree;

    bool hasFill() const { return shape.setting.valid && !shape.mesh.ibuffer.empty(); }
    bool hasStroke() const { return stroke.setting.valid && !stroke.mesh.ibuffer.empty(); }
    void expand(const BBox& bb);
    void update(const Matrix& transform, const RenderRegion& vport, ColorSpace cs, uint8_t opacity);
    void updateOpacity();
    void run(unsigned tid) override;
    void reset();
    void release(WgContext& context) override;

    RenderRegion region() override
    {
        auto& min = bbox.min;
        auto& max = bbox.max;
        return {int32_t(nearbyint(min.x)), int32_t(nearbyint(min.y)), int32_t(nearbyint(max.x)), int32_t(nearbyint(max.y))};
    }

    Type type() override { return Type::Shape; };
};

struct WgImage : WgPaint
{
    const RenderSurface* surface{};
    WgRenderSettings setting;
    WGPUTexture texture{};
    WGPUBindGroup bindGroup{};
    WgMesh mesh;
    uint16_t stamp = 0;
    FilterMethod filter = FilterMethod::Bilinear;

    void update(const RenderSurface* surface, const Matrix& transform);
    void setup(WGPUTexture texture, WGPUBindGroup bindGroup, const RenderSurface* surface, FilterMethod filter, uint16_t stamp);
    void release(WgTextureMgr& textures, WgContext& context);
    void reset();
    void release(WgContext& context) override;

    // TODO: return an elaborate bbox
    RenderRegion region() override { return viewport; }
    Type type() override { return Type::Picture; };
};

struct WgGeometryRange
{
    size_t vertexOffset;
    size_t indexOffset;
    uint32_t vertexCount;
    uint32_t indexCount;
};

struct WgSolidBatchRange : WgGeometryRange
{
    size_t colorOffset{};
    RenderRegion viewport;
    uint32_t viewMatIdx = UINT32_MAX;
};

struct WgImageBatchRange : WgGeometryRange
{
    size_t texCoordOffset{};
    RenderRegion viewport;
};

struct WgStencilBatchRange
{
    WgGeometryRange stencil;
    WgGeometryRange cover;
    size_t colorOffset{};
    RenderRegion viewport;
    FillRule fillRule;
    bool solidOnly;
};

struct WgRenderEffect
{
    WGPUBindGroup bindGroupParams{};
    WGPUBuffer bufferParams{};
    uint32_t extend;
    Point offset;

    void update(WgContext& context, WgShaderTypeEffectParams& params);
    void update(WgContext& context, RenderEffectMotionBlur* motion, const Matrix& transform);
    void update(WgContext& context, RenderEffectGaussianBlur* gaussian, const Matrix& transform);
    void update(WgContext& context, RenderEffectDropShadow* dropShadow, const Matrix& transform);
    void update(WgContext& context, RenderEffectFill* fill);
    void update(WgContext& context, RenderEffectTint* tint);
    void update(WgContext& context, RenderEffectTritone* tritone);
    void release(WgContext& context);
};

struct WgRenderEffectPool
{
    // pool contains all created but unused render effects
    Array<WgRenderEffect*> mPool;
    // list contains all created render effects to ensure that all created instances will be released
    Array<WgRenderEffect*> mList;

    WgRenderEffect* allocate(WgContext& context);
    void free(WgContext& context, WgRenderEffect* rdata);
    void release(WgContext& context);
};

struct WgStageBufferGeometry
{
    Array<uint8_t> vbuffer;
    Array<uint8_t> ibuffer;
    bool appendBatch(const Array<WgShape*>& renderShapes, WgGeometryRange& range, bool cover, WgStageBufferSolidColor* colors = nullptr, const Matrix& view = tvg::identity());

    WGPUBuffer vbuffer_gpu{};
    WGPUBuffer ibuffer_gpu{};

    void append(WgMesh* meshData);
    void append(WgImage* renderPicture);
    void appendImageBatch(const Array<WgImage*>& renderImages, WgImageBatchRange& range);
    void appendStencilBatch(const Array<WgShape*>& renderShapes, WgStencilBatchRange& range);
    void initialize(WgContext& context){};
    void release(WgContext& context);
    void clear();
    void flush(WgContext& context);
};

struct WgStageBufferSolidColor
{
    Array<RenderColor> vbuffer;
    WGPUBuffer vbuffer_gpu{};

    uint32_t append(const RenderColor& value)
    {
        vbuffer.push(value);
        return vbuffer.count - 1;
    }

    void appendRepeated(const RenderColor& value, uint32_t count);
    void release(WgContext& context);
    void clear();
    void flush(WgContext& context);
};

struct WgStageBufferUniformBase
{
    Array<WGPUBindGroup> bbuffer;

    void flush(WgContext& context, WGPUBuffer& buffer, const void* data, uint64_t reserved, uint32_t count, uint64_t stride);
    void releaseBindGroups(WgContext& context);
};

// typed uniform stage buffer with related bind groups handling
template<typename T>
struct WgStageBufferUniform : WgStageBufferUniformBase
{
    Array<T> ubuffer;
    WGPUBuffer ubuffer_gpu{};

    uint32_t append(const T& value)
    {
        ubuffer.push(value);
        return ubuffer.count - 1;
    }

    void flush(WgContext& context)
    {
        WgStageBufferUniformBase::flush(context, ubuffer_gpu, ubuffer.data, ubuffer.reserved * sizeof(T), ubuffer.count, sizeof(T));
    }

    WGPUBindGroup operator[](const uint32_t index) const
    {
        return bbuffer[index];
    }

    void clear()
    {
        ubuffer.clear();
    }

    void release(WgContext& context)
    {
        context.releaseBuffer(ubuffer_gpu);
        releaseBindGroups(context);
    }
};

#endif // _TVG_WG_RENDER_DATA_H_
