/*
 * Copyright (c) 2026 ThorVG project. All rights reserved.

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

static constexpr uint32_t COVER_VERTEX_COUNT = 6;

struct StencilCoverVertex
{
    float x, y;
    tvg::RGBA color;
};

static void writeStencilCoverSolidQuad(StencilCoverVertex* out, const RenderRegion& bbox, const RenderColor& color)
{
    tvg::RGBA rgba = {color.r, color.g, color.b, color.a};
    out[0] = {float(bbox.xMin), float(bbox.yMin), rgba};
    out[1] = {float(bbox.xMin), float(bbox.yMax), rgba};
    out[2] = {float(bbox.xMax), float(bbox.yMin), rgba};
    out[3] = {float(bbox.xMax), float(bbox.yMin), rgba};
    out[4] = {float(bbox.xMin), float(bbox.yMax), rgba};
    out[5] = {float(bbox.xMax), float(bbox.yMax), rgba};
}

static void addStencilCoverPositionLayout(GlRenderTask* task, GlStageBuffer* gpuBuffer, const RenderRegion& bbox)
{
    float vertex[] = {
        float(bbox.xMin), float(bbox.yMin),
        float(bbox.xMin), float(bbox.yMax),
        float(bbox.xMax), float(bbox.yMin),
        float(bbox.xMax), float(bbox.yMin),
        float(bbox.xMin), float(bbox.yMax),
        float(bbox.xMax), float(bbox.yMax)};
    task->addVertexLayout(GlVertexLayout{0, 2, 2 * sizeof(float), gpuBuffer->pushAux(vertex, sizeof(vertex)), GL_FLOAT, GL_FALSE, gpuBuffer->getAuxBufferId()});
}

static void addStencilCoverSolidLayout(GlRenderTask* task, GlStageBuffer* gpuBuffer, const RenderRegion& bbox, const RenderColor& color)
{
    StencilCoverVertex vertex[COVER_VERTEX_COUNT];
    writeStencilCoverSolidQuad(vertex, bbox, color);
    auto vertexOffset = gpuBuffer->pushAux(vertex, sizeof(vertex));
    auto auxBuffer = gpuBuffer->getAuxBufferId();
    task->addVertexLayout(GlVertexLayout{0, 2, sizeof(StencilCoverVertex), vertexOffset, GL_FLOAT, GL_FALSE, auxBuffer});
    task->addVertexLayout(GlVertexLayout{1, 4, sizeof(StencilCoverVertex), vertexOffset + 2 * sizeof(float), GL_UNSIGNED_BYTE, GL_TRUE, auxBuffer});
}

static void drawStencilGeometry(GlRenderTask* task, GlStageBuffer* gpuBuffer, const GlGeometryBuffer* buffer)
{
    auto vertexOffset = gpuBuffer->push(buffer->vertex.data, buffer->vertex.count * sizeof(Point));
    auto indexOffset = gpuBuffer->pushIndex(buffer->index.data, buffer->index.count * sizeof(uint32_t));
    task->addVertexLayout(GlVertexLayout{0, 2, 2 * sizeof(float), vertexOffset, GL_FLOAT, GL_FALSE, gpuBuffer->getBufferId()});
    task->setDrawRange(indexOffset, buffer->index.count);
}

void GlStencilCoverTask::stage(GlStageBuffer& gpuBuffer)
{
    if (items.empty()) return;

    uint32_t i = 0;
    while (i < items.count) {
        const auto& first = items[i];
        uint32_t totalVerts = first.stencilBuffer->vertex.count;
        uint32_t totalIndices = first.stencilBuffer->index.count;
        auto mergedViewport = first.viewport;
        auto depth = first.drawDepth;

        uint32_t j = i + 1;
        while (j < items.count && items[j].viewBounds == first.viewBounds && items[j].viewMatrix == first.viewMatrix) {
            totalVerts += items[j].stencilBuffer->vertex.count;
            totalIndices += items[j].stencilBuffer->index.count;
            mergedViewport.add(items[j].viewport);
            depth = items[j].drawDepth;
            ++j;
        }

        Point* vDst = nullptr;
        auto vOffset = gpuBuffer.reserveVertex(totalVerts * sizeof(Point), reinterpret_cast<void**>(&vDst));
        uint32_t* iDst = nullptr;
        auto iOffset = gpuBuffer.reserveIndex(totalIndices * sizeof(uint32_t), reinterpret_cast<void**>(&iDst));

        uint32_t baseVertex = 0;
        for (uint32_t k = i; k < j; ++k) {
            const auto* buf = items[k].stencilBuffer;
            if (buf->vertex.count > 0) {
                memcpy(vDst, buf->vertex.data, buf->vertex.count * sizeof(Point));
                vDst += buf->vertex.count;
            }
            for (uint32_t m = 0; m < buf->index.count; ++m) {
                iDst[m] = buf->index[m] + baseVertex;
            }
            iDst += buf->index.count;
            baseVertex += buf->vertex.count;
        }

        auto sTask = new GlRenderTask(stencilProgram);
        sTask->setViewMatrix(first.viewMatrix);
        sTask->drawDepth = depth;
        sTask->setViewport(mergedViewport);
        sTask->addVertexLayout(GlVertexLayout{0, 2, sizeof(Point), vOffset, GL_FLOAT, GL_FALSE, gpuBuffer.getBufferId()});
        sTask->setDrawRange(iOffset, totalIndices);
        stencilTasks.push(sTask);
        i = j;
    }

    i = 0;
    while (i < items.count) {
        if (items[i].cover) {
            auto cTask = items[i].cover;
            items[i].cover = nullptr;
            if (items[i].hasColor) addStencilCoverSolidLayout(cTask, &gpuBuffer, items[i].bbox, items[i].color);
            else addStencilCoverPositionLayout(cTask, &gpuBuffer, items[i].bbox);
            cTask->useDrawArrays = true;
            cTask->arrayMode = GL_TRIANGLES;
            cTask->arrayOffset = 0;
            cTask->indexCnt = COVER_VERTEX_COUNT;
            coverTasks.push(cTask);
            ++i;
            continue;
        }

        const auto& first = items[i];
        auto mergedViewport = first.viewport;
        auto depth = first.drawDepth;
        uint32_t j = i + 1;
        while (j < items.count && !items[j].cover && items[j].viewBounds == first.viewBounds && items[j].blendMethod == first.blendMethod && items[j].viewMatrix == first.viewMatrix) {
            mergedViewport.add(items[j].viewport);
            depth = items[j].drawDepth;
            ++j;
        }

        auto quadCount = j - i;
        StencilCoverVertex* vDst = nullptr;
        auto vOffset = gpuBuffer.reserveAux(quadCount * COVER_VERTEX_COUNT * sizeof(StencilCoverVertex), reinterpret_cast<void**>(&vDst));
        for (uint32_t k = i; k < j; ++k) {
            writeStencilCoverSolidQuad(vDst, items[k].bbox, items[k].color);
            vDst += COVER_VERTEX_COUNT;
        }

        auto cTask = new GlRenderTask(colorProgram, first.blendMethod);
        cTask->setViewMatrix(first.viewMatrix);
        cTask->drawDepth = depth;
        cTask->setViewport(mergedViewport);
        auto auxId = gpuBuffer.getAuxBufferId();
        cTask->addVertexLayout(GlVertexLayout{0, 2, sizeof(StencilCoverVertex), vOffset, GL_FLOAT, GL_FALSE, auxId});
        cTask->addVertexLayout(GlVertexLayout{1, 4, sizeof(StencilCoverVertex), vOffset + 2 * sizeof(float), GL_UNSIGNED_BYTE, GL_TRUE, auxId});
        cTask->useDrawArrays = true;
        cTask->arrayMode = GL_TRIANGLES;
        cTask->arrayOffset = 0;
        cTask->indexCnt = quadCount * COVER_VERTEX_COUNT;
        coverTasks.push(cTask);
        i = j;
    }
    items.clear();
}

void GlStencilCoverBatch::draw(GlRenderer& renderer, const GlShape& shape, RenderUpdateFlag flag, GlStencilMode mode, GlRenderTask* cover, const RenderColor* color, const Matrix& viewMatrix, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    auto pass = renderer.currentPass();
    auto clipped = !shape.clips.empty();

    if (mode == GlStencilMode::None) {
        shape.geometry.draw(cover, &renderer.mGpuBuffer, flag);
        GpuScheduleMatch match = {};
        if (!clipped) {
            GpuBatchRequest req = {{viewBounds, 0, GpuBatchKind::Single, renderer.mBlendMethod, 0, 255}, viewRegion, 0, 0, false, pass->getViewport().sh() > pass->getViewport().sw()};
            match = renderer.mBatchScheduler.schedule(pass, pass->taskData(), pass->taskCount(), req);
        }
        pass->addRenderTask(cover);
        renderer.mBatchScheduler.bindTask(match, cover);
        return;
    }

    auto stroke = (flag & RenderUpdateFlag::Stroke) || (flag & RenderUpdateFlag::GradientStroke);
    auto bbox = stroke ? shape.geometry.strokeBBox : shape.geometry.fillBBox;
    auto stencilBuffer = stroke ? &shape.geometry.stroke : &shape.geometry.fill;

    if (clipped) {
        if (!cover) {
            cover = new GlRenderTask(renderer.mPrograms[GlRenderer::RT_Color], renderer.mBlendMethod);
            cover->setViewMatrix(viewMatrix);
            cover->setDrawDepth(depth);
            cover->setViewport(viewRegion);
        }
        if (color) addStencilCoverSolidLayout(cover, &renderer.mGpuBuffer, bbox, *color);
        else addStencilCoverPositionLayout(cover, &renderer.mGpuBuffer, bbox);
        cover->useDrawArrays = true;
        cover->arrayMode = GL_TRIANGLES;
        cover->arrayOffset = 0;
        cover->indexCnt = COVER_VERTEX_COUNT;

        auto stencil = new GlRenderTask(renderer.mPrograms[GlRenderer::RT_Stencil]);
        stencil->setViewMatrix(viewMatrix);
        stencil->setDrawDepth(depth);
        stencil->setViewport(viewRegion);
        drawStencilGeometry(stencil, &renderer.mGpuBuffer, stencilBuffer);
        pass->addRenderTask(new GlStencilCoverTask(stencil, cover, mode));
        return;
    }

    GpuBatchRequest req = {
        {{}, 0, GpuBatchKind::Stencil, BlendMethod::Normal, static_cast<uint8_t>(mode), 255},
        viewRegion,
        stencilBuffer->vertex.count,
        stencilBuffer->index.count,
        true,
        pass->getViewport().sh() > pass->getViewport().sw(),
    };
    auto match = renderer.mBatchScheduler.schedule(pass, pass->taskData(), pass->taskCount(), req);
    GlStencilCoverTask::Item item = {
        stencilBuffer,
        cover,
        viewMatrix,
        bbox,
        viewRegion,
        viewBounds,
        static_cast<float>(depth),
        color ? *color : RenderColor{},
        renderer.mBlendMethod,
        color != nullptr,
    };
    if (match.matched) {
        static_cast<GlStencilCoverTask*>(match.task)->items.push(item);
        return;
    }

    auto task = new GlStencilCoverTask(renderer.mPrograms[GlRenderer::RT_Stencil], renderer.mPrograms[GlRenderer::RT_Color], mode);
    task->items.push(item);
    pass->addRenderTask(task);
    renderer.mBatchScheduler.bindTask(match, task);
}
