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

#include "tvgGlBatcher.h"

void GlBatcher::addSolid(GlRenderPass* pass, GlProgram* program, BlendMethod blend, const GlShape& shape, const RenderColor& color, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    const auto& buffer = shape.geometry.fill;
    if (buffer.vertex.count == 0 || buffer.index.count == 0) return;

    RenderColor batchColor = {color.r, color.g, color.b, MULTIPLY(color.a, shape.opacity)};
    addDraw(pass, program, blend, &shape.geometry, batchColor, 0, 255, false, depth, viewRegion, viewBounds);
}

void GlBatcher::addImage(GlRenderPass* pass, GlProgram* program, BlendMethod blend, const GlImage& image, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    const auto& buffer = image.geometry.fill;
    if (buffer.vertex.count == 0 || buffer.index.count == 0) return;

    addDraw(pass, program, blend, &image.geometry, {}, image.texId, image.opacity, true, depth, viewRegion, viewBounds);
}

void GlBatcher::addDraw(GlRenderPass* pass, GlProgram* program, BlendMethod blend, const GlGeometry* geometry, const RenderColor& color, GLuint texId, uint8_t opacity, bool isImage, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    const auto& buffer = geometry->fill;
    auto viewport = RenderRegion::intersect(viewRegion, viewBounds);

    auto backdrop = !gpuNativeBlend(blend);
    GpuBatchRequest req = {
        {viewBounds, isImage ? uintptr_t(texId) : uintptr_t(0), isImage ? GpuBatchKind::Image : GpuBatchKind::Solid, blend, 0, opacity},
        viewport,
        buffer.vertex.count,
        buffer.index.count,
        backdrop,
        pass->getViewport().sh() > pass->getViewport().sw(),
        backdrop,
    };
    auto match = mScheduler.schedule(pass, pass->taskData(), pass->taskCount(), req);
    if (match.task) {
        auto task = static_cast<GlSolidBatchTask*>(match.task);
        task->items.push({geometry, color});
        task->setDrawDepth(depth);
        task->setViewport(mScheduler.bounds(match));
        return;
    }

    auto task = new GlSolidBatchTask(program, blend);
    if (backdrop) task->backdrop = pass->getTextureId();
    task->setViewMatrix(pass->getViewMatrix());
    task->setDrawDepth(depth);
    task->setViewport(viewport);
    task->texId = texId;
    task->opacity = opacity;
    task->isImage = isImage;
    task->items.push({geometry, color});
    pass->addRenderTask(task);
    mScheduler.bindTask(match, task);
}

void GlBatcher::addStencil(GlRenderPass* pass, GlProgram* stencilProgram, GlProgram* colorProgram, GlStencilMode mode, const GlStencilCoverTask::Item& item)
{
    GpuBatchRequest req = {
        {{}, 0, GpuBatchKind::Stencil, BlendMethod::Normal, static_cast<uint8_t>(mode), 255},
        item.viewport,
        item.stencilBuffer->vertex.count,
        item.stencilBuffer->index.count,
        true,
        pass->getViewport().sh() > pass->getViewport().sw(),
        item.cover && item.cover->backdrop,
    };
    auto match = mScheduler.schedule(pass, pass->taskData(), pass->taskCount(), req);
    if (match.task) {
        static_cast<GlStencilCoverTask*>(match.task)->items.push(item);
        return;
    }

    auto task = new GlStencilCoverTask(stencilProgram, colorProgram, mode);
    task->items.push(item);
    pass->addRenderTask(task);
    mScheduler.bindTask(match, task);
}

void GlBatcher::addSingle(GlRenderPass* pass, GlRenderTask* task, BlendMethod blend, bool clipped, const RenderRegion& viewRegion, const RenderRegion& viewBounds)
{
    GpuScheduleMatch match = {};
    if (!clipped) {
        GpuBatchRequest req = {{viewBounds, 0, GpuBatchKind::Single, blend, 0, 255}, viewRegion, 0, 0, false, pass->getViewport().sh() > pass->getViewport().sw()};
        match = mScheduler.schedule(pass, pass->taskData(), pass->taskCount(), req);
    }
    pass->addRenderTask(task);
    mScheduler.bindTask(match, task);
}
