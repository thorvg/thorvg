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

#include "tvgGlRenderer.h"

struct GlSolidBatchTask : GlRenderTask
{
    struct Item
    {
        const GlGeometry* geometry;
        RenderColor color;
    };

    Array<Item> items;
    GLuint texId = 0;
    uint8_t opacity = 0;
    bool isImage = false;

    GlSolidBatchTask(GlProgram* program, BlendMethod blendMethod) :
        GlRenderTask(program, blendMethod) {}

    void stage(GlStageBuffer& gpuBuffer) override
    {
        if (items.empty()) return;

        if (isImage) {
            addBindResource(GlBindingResource{
                1,
                GlShaderUniformBlock::ColorInfo,
                gpuBuffer.getBufferId(),
                gpuBuffer.getImageOpacityOffset(opacity),
                sizeof(GlImageOpacityBlock),
            });
            addBindResource(GlBindingResource{0, texId, GlShaderUniform::Texture});
        }

        if (items.count == 1) {
            items[0].geometry->draw(this, &gpuBuffer, isImage ? RenderUpdateFlag::Image : RenderUpdateFlag::Color);
            if (!isImage) {
                const auto& c = items[0].color;
                setVertexColor(c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f);
            }
            items.clear();
            return;
        }

        uint32_t totalPoints = 0;
        uint32_t totalIndices = 0;
        for (auto& item : items) {
            const auto& fill = item.geometry->fill;
            totalPoints += fill.vertex.count;
            totalIndices += fill.index.count;
        }

        Point* vDst = nullptr;
        auto vertexOffset = gpuBuffer.reserveVertex(totalPoints * sizeof(Point), reinterpret_cast<void**>(&vDst));
        uint32_t* iDst = nullptr;
        auto indexOffset = gpuBuffer.reserveIndex(totalIndices * sizeof(uint32_t), reinterpret_cast<void**>(&iDst));
        tvg::RGBA* cDst = nullptr;
        uint32_t colorOffset = 0;
        if (!isImage) {
            colorOffset = gpuBuffer.reserveAux(totalPoints * sizeof(tvg::RGBA), reinterpret_cast<void**>(&cDst));
        }

        uint32_t baseVertex = 0;
        for (auto& item : items) {
            const auto& fill = item.geometry->fill;
            if (fill.vertex.count > 0) {
                memcpy(vDst, fill.vertex.data, fill.vertex.count * sizeof(Point));
                vDst += fill.vertex.count;
            }
            for (uint32_t i = 0; i < fill.index.count; ++i) {
                iDst[i] = fill.index[i] + baseVertex;
            }
            iDst += fill.index.count;
            if (isImage) {
                baseVertex += fill.vertex.count / 2;
            } else {
                for (uint32_t i = 0; i < fill.vertex.count; ++i) {
                    cDst[i] = {item.color.r, item.color.g, item.color.b, item.color.a};
                }
                cDst += fill.vertex.count;
                baseVertex += fill.vertex.count;
            }
        }

        if (isImage) {
            addVertexLayout(GlVertexLayout{0, 2, 2 * sizeof(Point), vertexOffset, GL_FLOAT, GL_FALSE, gpuBuffer.getBufferId()});
            addVertexLayout(GlVertexLayout{1, 2, 2 * sizeof(Point), vertexOffset + sizeof(Point), GL_FLOAT, GL_FALSE, gpuBuffer.getBufferId()});
        } else {
            addVertexLayout(GlVertexLayout{0, 2, sizeof(Point), vertexOffset, GL_FLOAT, GL_FALSE, gpuBuffer.getBufferId()});
            addVertexLayout(GlVertexLayout{1, 4, sizeof(tvg::RGBA), colorOffset, GL_UNSIGNED_BYTE, GL_TRUE, gpuBuffer.getAuxBufferId()});
        }
        setDrawRange(indexOffset, totalIndices);
        items.clear();
    }
};

void GlSolidBatch::draw(GlRenderer& renderer, GlShape& shape, const RenderColor& color, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    auto buffer = &shape.geometry.fill;
    if (buffer->vertex.count == 0 || buffer->index.count == 0) return;

    auto batchColor = color;
    batchColor.a = MULTIPLY(color.a, shape.opacity);
    DrawData data = {
        &shape.geometry,
        renderer.mPrograms[GlRenderer::RT_Color],
        RenderUpdateFlag::Color,
        batchColor,
        0,
        0,
    };
    draw(renderer, data, depth, viewRegion, viewBounds);
}

void GlSolidBatch::draw(GlRenderer& renderer, GlImage& image, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    auto buffer = &image.geometry.fill;
    if (buffer->vertex.count == 0 || buffer->index.count == 0) return;

    DrawData data = {
        &image.geometry,
        renderer.mPrograms[GlRenderer::RT_Image],
        RenderUpdateFlag::Image,
        {},
        image.texId,
        image.opacity,
    };
    draw(renderer, data, depth, viewRegion, viewBounds);
}

void GlSolidBatch::draw(GlRenderer& renderer, const DrawData& data, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    auto pass = renderer.currentPass();
    auto buffer = &data.geometry->fill;
    auto isImage = (data.flag == RenderUpdateFlag::Image);
    auto viewport = viewRegion;
    viewport.intersect(viewBounds);

    GpuBatchRequest req = {
        {viewBounds, isImage ? uintptr_t(data.texId) : uintptr_t(0), isImage ? GpuBatchKind::Image : GpuBatchKind::Solid, renderer.mBlendMethod, 0, isImage ? static_cast<uint8_t>(data.opacity) : uint8_t(255)},
        viewport,
        buffer->vertex.count,
        buffer->index.count,
        false,
        pass->getViewport().sh() > pass->getViewport().sw(),
    };
    auto match = renderer.mBatchScheduler.schedule(pass, pass->taskData(), pass->taskCount(), req);
    if (match.matched) {
        auto task = static_cast<GlSolidBatchTask*>(match.task);
        task->items.push({data.geometry, data.color});
        task->setDrawDepth(depth);
        auto mergedVp = task->viewport;
        mergedVp.add(viewport);
        task->setViewport(mergedVp);
        return;
    }

    auto task = new GlSolidBatchTask(data.program, renderer.mBlendMethod);
    task->setViewMatrix(pass->getViewMatrix());
    task->setDrawDepth(depth);
    task->setViewport(viewport);
    task->texId = data.texId;
    task->opacity = static_cast<uint8_t>(data.opacity);
    task->isImage = isImage;
    task->items.push({data.geometry, data.color});
    pass->addRenderTask(task);
    renderer.mBatchScheduler.bindTask(match, task);
}
