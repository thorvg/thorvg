/*
 * Copyright (c) 2023 - 2026 ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in
 all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "tvgGlRenderPass.h"

static Matrix _viewMatrix(const RenderRegion& vp)
{
    Matrix postMatrix = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    translate(&postMatrix, {(float)-vp.sx(), (float)-vp.sy()});

    Matrix mvp = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    mvp.e11 = 2.f / vp.w();
    mvp.e22 = -2.f / vp.h();
    mvp.e13 = -1.f;
    mvp.e23 = 1.f;
    return mvp * postMatrix;
}

GlRenderPass::GlRenderPass(GlRenderTarget* fbo, GlPrograms& programs, GlStageBuffer& gpuBuffer, GpuBatchScheduler& scheduler) :
    fbo(fbo), mPrograms(programs), mGpuBuffer(gpuBuffer), mScheduler(scheduler), mViewMatrix(tvg::identity())
{
    if (fbo) mViewMatrix = _viewMatrix(fbo->viewport);
}

GlRenderPass::~GlRenderPass()
{
    if (mTasks.empty()) return;

    for (auto& p : mTasks) delete (p);

    mTasks.clear();
}

Matrix GlRenderPass::getViewMatrix(const GlGeometry& geometry, RenderUpdateFlag flag) const
{
    // Strokes are stored in local coordinates, fills in world coordinates.
    if ((flag & RenderUpdateFlag::Stroke) || (flag & RenderUpdateFlag::GradientStroke)) return mViewMatrix * geometry.matrix;
    return mViewMatrix;
}

void GlRenderPass::addRenderTask(GlRenderTask* task)
{
    mTasks.push(task);
}

void GlRenderPass::addSolid(const GlGeometry& geometry, const RenderColor& color, BlendMethod blend, int32_t depth, const RenderRegion& bounds, const RenderRegion& viewport)
{
    GpuBatch batch;
    batch.type = GpuBatch::Solid;
    batch.blend = blend;
    batch.viewport = viewport;
    batch.partialResolve = !gpuNativeBlend(blend);
    addBatch(batch, {&geometry, color}, depth, bounds);
}

void GlRenderPass::addImage(const GlImage& image, BlendMethod blend, int32_t depth, const RenderRegion& bounds)
{
    GpuBatch batch;
    batch.type = GpuBatch::Image;
    batch.blend = blend;
    batch.viewport = getViewport();
    batch.resource = image.texId;
    batch.opacity = image.opacity;
    addBatch(batch, {&image.geometry, {}}, depth, bounds);
}

void GlRenderPass::addBatch(GpuBatch& batch, const GlBatchTask::Item& item, int32_t depth, const RenderRegion& bounds)
{
    batch.vertexCount = item.geometry->fill.vertex.count;
    batch.indexCount = item.geometry->fill.index.count;

    GlBatchTask* task;
    if (auto slot = mScheduler.schedule(mTasks.count, batch, bounds)) {
        task = static_cast<GlBatchTask*>(mTasks[slot->index]);
        task->append(item, *slot);
    } else {
        auto type = batch.type == GpuBatch::Image ? GlPrograms::Image : GlPrograms::Color;
        auto program = batch.partialResolve ? mPrograms.blend(batch.blend, GlBlendSource::Solid) : mPrograms[type];
        task = new GlBatchTask(program, batch, item);
        if (batch.partialResolve) task->backdrop = getTextureId();
        task->setViewMatrix(mViewMatrix);
        task->viewport = bounds;
        if (batch.type == GpuBatch::Image) task->bindImage(mGpuBuffer, static_cast<GLuint>(batch.resource), batch.opacity);
        mTasks.push(task);
    }
    task->setDrawDepth(depth);
}

void GlRenderPass::addPrimitive(const GlShape& shape, RenderUpdateFlag flag, GlStencilMode mode, GlStencilCoverTask::Item& item)
{
    item.viewMatrix = getViewMatrix(shape.geometry, flag);
    if (item.cover) {
        item.cover->setViewMatrix(item.viewMatrix);
        item.cover->setDrawDepth(item.drawDepth);
        item.cover->setViewport(item.viewport);
    }

    auto clipped = !shape.clips.empty();
    if (mode == GlStencilMode::None) {
        shape.geometry.draw(item.cover, &mGpuBuffer, flag);
        if (!clipped) mScheduler.schedule(mTasks.count, {}, item.viewport);
        mTasks.push(item.cover);
        return;
    }

    if (!clipped) {
        GpuBatch batch;
        batch.type = GpuBatch::Stencil;
        batch.mode = static_cast<uint8_t>(mode);
        batch.vertexCount = item.stencilBuffer->vertex.count;
        batch.indexCount = item.stencilBuffer->index.count;
        batch.partialResolve = item.cover && item.cover->backdrop;
        batch.viewport = getViewport();
        if (auto slot = mScheduler.schedule(mTasks.count, batch, item.viewport)) {
            static_cast<GlStencilCoverTask*>(mTasks[slot->index])->items.push(item);
            return;
        }
    }

    auto task = new GlStencilCoverTask(mPrograms[GlPrograms::Stencil], mPrograms[GlPrograms::Color], mode);
    if (clipped) task->stage(mGpuBuffer, &item, 1);
    else task->items.push(item);
    mTasks.push(task);
}
