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

#include <algorithm>
#include "tvgGlRenderTask.h"
#include "tvgGlGpuBuffer.h"
#include "tvgGlRenderPass.h"

#if !defined(THORVG_GL_TARGET_GL)
static void clearColorTarget(GlStateCache& state, uint32_t width, uint32_t height)
{
    state.scissor(0, 0, width, height);
    state.clearColor(0.0f, 0.0f, 0.0f, 0.0f);
    GL_CHECK(glClear(GL_COLOR_BUFFER_BIT));
}
#endif

/************************************************************************/
/* GlRenderTask Class Implementation                                    */
/************************************************************************/

void GlRenderTask::draw(GlStateCache& state, const RenderRegion& scissor)
{
    // bind shader
    state.useProgram(program->getProgramId());

    int32_t dLoc = program->getUniformLocation(GlShaderUniform::Depth);
    if (dLoc >= 0) {
        GL_CHECK(glUniform1f(dLoc, drawDepth));
    }

    int32_t vLoc = program->getUniformLocation(GlShaderUniform::ViewMatrix);
    if (vLoc >= 0) {
        const auto& matrix = useViewMatrix ? viewMatrix : tvg::identity();
        float viewMat3[9];
        getMatrix3(matrix, viewMat3);
        GL_CHECK(glUniformMatrix3fv(vLoc, 1, GL_FALSE, viewMat3));
    }

    // setup scissor rect
    state.scissor(scissor.sx(), scissor.sy(), scissor.sw(), scissor.sh());

    // setup attribute layout
    state.beginVertexLayout();
    for (auto& layout : vertexLayout) {
        assert(layout.arrayBufferId);
        state.setVertexAttribPointer(layout.index, layout.size, layout.type, layout.normalized, layout.stride, layout.offset, layout.arrayBufferId);
    }
    if (useVertexColor) {
        auto& c = vertexColor;
        state.setVertexAttrib4f(1, c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f);
    }
    if (imageOpacity >= 0) state.setVertexAttrib4f(2, imageOpacity, 0.f, 0.f, 1.f);
    state.endVertexLayout();

    // binding uniforms
    for (uint32_t i = 0; i < bindResources.count; i++) {
        const auto& binding = bindResources[i];
        if (binding.type == GlBindingType::kTexture) {
            state.bindTexture2D(GL_TEXTURE0 + binding.bindPoint, binding.resourceId);
            program->setSampler(binding.uniform, static_cast<int32_t>(binding.bindPoint));
        } else if (binding.type == GlBindingType::kUniformBuffer) {
            GL_CHECK(glBindBufferRange(GL_UNIFORM_BUFFER, binding.bindPoint, binding.resourceId, binding.bufferOffset, binding.bufferRange));
        }
    }

    // Native blending on premultiplied shader output.
    switch (blendMethod) {
        case BlendMethod::Normal:
            state.blendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case BlendMethod::Screen:
            state.blendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_COLOR, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case BlendMethod::Exclusion:
            state.blendFuncSeparate(GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case BlendMethod::Add:  // Porter-Duff lighter: add both RGB and alpha.
            state.blendFuncSeparate(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
            break;
        default: break;
    }

    if (useDrawArrays) {
        GL_CHECK(glDrawArrays(GL_TRIANGLES, 0, indexCnt));
    } else {
        GL_CHECK(glDrawElements(GL_TRIANGLES, indexCnt, GL_UNSIGNED_INT, reinterpret_cast<void*>(indexOffset)));
    }
}

void GlRenderTask::addVertexLayout(const GlVertexLayout& layout)
{
    assert(layout.arrayBufferId);
    vertexLayout.push(layout);
}

void GlRenderTask::addBindResource(const GlBindingResource& binding)
{
    if (binding.type == GlBindingType::kUniformBuffer) {
        assert(program);
        if (program->getUniformBlockIndex(binding.uniformBlock) < 0) return;
        if (!program->setUniformBlockBinding(binding.uniformBlock, binding.bindPoint)) {
            TVGERR("GL_ENGINE", "Conflicting uniform block binding for program %u", program->getProgramId());
            return;
        }
    }
    bindResources.push(binding);
}

void GlRenderTask::bindImage(GLuint texture, uint8_t opacity)
{
    imageOpacity = opacity;
    addBindResource({0, texture, GlShaderUniform::Texture});
}

void GlRenderTask::setDrawRange(uint32_t offset, uint32_t count)
{
    useDrawArrays = false;
    indexOffset = offset;
    indexCnt = count;
}


void GlRenderTask::setViewport(const RenderRegion &viewport)
{
    this->viewport = viewport;
    this->viewport.xMax = std::max(viewport.xMin, viewport.xMax);
    this->viewport.yMax = std::max(viewport.yMin, viewport.yMax);
}

void GlBatchTask::append(const Item& item, const GpuBatchScheduler::Slot& slot)
{
    if (image && imageOpacity != item.color.a) imageOpacity = -1;
    items.push(item);
    viewport = slot.bounds.region;
    vertexCount = slot.batch.vertexCount;
    indexCnt = slot.batch.indexCount;
}

void GlBatchTask::run(GlStateCache& state)
{
    // Only unclipped root images are batched. Share their scissor without
    // widening the bounds used to detect overlapping draws.
    draw(state, image ? first.geometry->viewport : viewport);
}

void GlBatchTask::stage(GlStageBuffer& gpuBuffer)
{
    if (items.empty()) {
        first.geometry->draw(this, &gpuBuffer, image ? RenderUpdateFlag::Image : RenderUpdateFlag::Color);
        if (!image) setVertexColor(first.color);
        return;
    }

    uint32_t vertexOffset, colorOffset;
    auto vertices = gpuBuffer.reserveVertex(vertexCount, vertexOffset);
    auto indices = gpuBuffer.reserveIndex(indexCnt, indexOffset);
    auto colors = image ? nullptr : static_cast<RenderColor*>(gpuBuffer.reserveAux(vertexCount * sizeof(RenderColor), colorOffset));
    auto opacities = image && imageOpacity < 0 ? static_cast<uint8_t*>(gpuBuffer.reserveAux(vertexCount / 2, colorOffset)) : nullptr;

    auto base = 0u;
    auto append = [&](const Item& item) {
        auto& fill = item.geometry->fill;
        gpuAppendMesh(fill.vertex, fill.index, vertices, indices, base);
        if (image) {
            if (opacities) opacities = std::fill_n(opacities, fill.vertex.count / 2, item.color.a);
            base += fill.vertex.count / 2;  // position and UV
        } else {
            colors = std::fill_n(colors, fill.vertex.count, item.color);
            base += fill.vertex.count;
        }
    };
    append(first);
    for (auto& item : items)
        append(item);

    auto id = gpuBuffer.getBufferId();
    if (image) {
        addVertexLayout({0, 2, 2 * sizeof(Point), vertexOffset, GL_FLOAT, GL_FALSE, id});
        addVertexLayout({1, 2, 2 * sizeof(Point), vertexOffset + sizeof(Point), GL_FLOAT, GL_FALSE, id});
        if (opacities) addVertexLayout({2, 1, sizeof(uint8_t), colorOffset, GL_UNSIGNED_BYTE, GL_FALSE, gpuBuffer.getAuxBufferId()});
    } else {
        addVertexLayout({0, 2, sizeof(Point), vertexOffset, GL_FLOAT, GL_FALSE, id});
        addVertexLayout({1, 4, sizeof(RenderColor), colorOffset, GL_UNSIGNED_BYTE, GL_TRUE, gpuBuffer.getAuxBufferId()});
    }
}

/************************************************************************/
/* GlStencilCoverTask Class Implementation                              */
/************************************************************************/

GlStencilCoverTask::~GlStencilCoverTask()
{
    for (auto& item : items)
        delete item.cover;
    for (auto task : stencilTasks)
        delete task;
    for (auto task : coverTasks)
        delete task;
}

void GlStencilCoverTask::stage(GlStageBuffer& gpuBuffer)
{
    if (items.empty()) return;
    stage(gpuBuffer, items.data, items.count);
    items.clear();
}

void GlStencilCoverTask::stage(GlStageBuffer& gpuBuffer, const Item* batch, uint32_t count)
{
    auto end = batch + count;
    viewport = batch->viewport;
    auto sameView = [](const Item* a, const Item* b) {
        return a->viewBounds == b->viewBounds && a->viewMatrix == b->viewMatrix;
    };

    // Disjoint draws share the stencil, but local strokes may have different transforms.
    for (auto first = batch; first < end;) {
        auto vertexCount = first->stencilBuffer->vertex.count;
        auto indexCount = first->stencilBuffer->index.count;
        auto region = first->viewport;
        auto next = first + 1;
        while (next < end && sameView(first, next)) {
            vertexCount += next->stencilBuffer->vertex.count;
            indexCount += next->stencilBuffer->index.count;
            region.add(next->viewport);
            ++next;
        }

        auto task = new GlRenderTask(stencilProgram);
        task->setViewMatrix(first->viewMatrix);
        task->setDrawDepth((next - 1)->drawDepth);
        task->viewport = region;
        viewport.add(region);

        uint32_t offset;
        auto vertices = gpuBuffer.reserveVertex(vertexCount, offset);
        auto indices = gpuBuffer.reserveIndex(indexCount, task->indexOffset);
        auto base = 0u;
        for (auto item = first; item < next; ++item) {
            auto& mesh = *item->stencilBuffer;
            gpuAppendMesh(mesh.vertex, mesh.index, vertices, indices, base);
            base += mesh.vertex.count;
        }
        task->addVertexLayout({0, 2, sizeof(Point), offset, GL_FLOAT, GL_FALSE, gpuBuffer.getBufferId()});
        task->indexCnt = indexCount;
        stencilTasks.push(task);
        first = next;
    }

    // Gradients and shader blends already have a task. Group adjacent solid covers.
    for (auto first = batch; first < end;) {
        auto task = first->cover;
        auto next = first + 1;
        if (!task) {
            task = new GlRenderTask(colorProgram, first->blendMethod);
            task->viewport = first->viewport;
            while (next < end && !next->cover && next->blendMethod == first->blendMethod && sameView(first, next)) {
                task->viewport.add(next->viewport);
                ++next;
            }
            task->setViewMatrix(first->viewMatrix);
            task->setDrawDepth((next - 1)->drawDepth);
        }

        constexpr uint32_t QUAD_SIZE = 6;
        auto vertexCount = static_cast<uint32_t>(next - first) * QUAD_SIZE;
        auto size = vertexCount * sizeof(Point);
        uint32_t offset;
        auto vertices = static_cast<Point*>(gpuBuffer.reserveAux(size + (first->hasColor ? vertexCount * sizeof(RenderColor) : 0), offset));
        auto colors = reinterpret_cast<RenderColor*>(vertices + vertexCount);
        for (auto item = first; item < next; ++item) {
            auto& box = item->bbox;
            vertices[0] = {float(box.xMin), float(box.yMin)};
            vertices[1] = {float(box.xMin), float(box.yMax)};
            vertices[2] = {float(box.xMax), float(box.yMin)};
            vertices[3] = vertices[2];
            vertices[4] = vertices[1];
            vertices[5] = {float(box.xMax), float(box.yMax)};
            vertices += QUAD_SIZE;
            if (first->hasColor) colors = std::fill_n(colors, QUAD_SIZE, item->color);
        }
        auto id = gpuBuffer.getAuxBufferId();
        task->addVertexLayout({0, 2, sizeof(Point), offset, GL_FLOAT, GL_FALSE, id});
        if (first->hasColor) task->addVertexLayout({1, 4, sizeof(RenderColor), offset + size, GL_UNSIGNED_BYTE, GL_TRUE, id});
        task->useDrawArrays = true;
        task->indexCnt = vertexCount;
        coverTasks.push(task);
        first = next;
    }
}

void GlStencilCoverTask::run(GlStateCache& state)
{
    state.enable(GL_STENCIL_TEST);

    if (stencilMode == GlStencilMode::Stroke) {
        state.stencilFunc(GL_NOTEQUAL, 0x1, 0xFF);
        state.stencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    } else {
        state.stencilFuncSeparate(GL_FRONT, GL_ALWAYS, 0x0, 0xFF);
        state.stencilOpSeparate(GL_FRONT, GL_KEEP, GL_KEEP, GL_INCR_WRAP);

        state.stencilFuncSeparate(GL_BACK, GL_ALWAYS, 0x0, 0xFF);
        state.stencilOpSeparate(GL_BACK, GL_KEEP, GL_KEEP, GL_DECR_WRAP);
    }
    state.colorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

    for (auto& p : stencilTasks) p->run(state);

    if (stencilMode == GlStencilMode::FillEvenOdd) {
        state.stencilFunc(GL_NOTEQUAL, 0x00, 0x01);
        state.stencilOp(GL_REPLACE, GL_KEEP, GL_REPLACE);
    } else {
        state.stencilFunc(GL_NOTEQUAL, 0x0, 0xFF);
        state.stencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    }

    state.colorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    for (auto& p : coverTasks) p->run(state);

    state.disable(GL_STENCIL_TEST);
}


void GlStencilCoverTask::normalizeDrawDepth(int32_t maxDepth)
{
    for (auto& p : coverTasks) p->normalizeDrawDepth(maxDepth);
    for (auto& p : stencilTasks) p->normalizeDrawDepth(maxDepth);
}


/************************************************************************/
/* GlComposeTask Class Implementation                                   */
/************************************************************************/

GlComposeTask::GlComposeTask(GlProgram* program, GLuint target, GlRenderTarget* fbo, Array<GlRenderTask*>&& tasks) :
    GlRenderTask(program), targetFbo(target), fbo(fbo)
{
    this->tasks.push(tasks);
    tasks.clear();
}

GlComposeTask::~GlComposeTask()
{
    for (auto& p : tasks) delete (p);
    tasks.clear();
}

void GlComposeTask::run(GlStateCache& state)
{
    state.bindFramebuffer(GL_FRAMEBUFFER, getSelfFbo());

    // we must clear all area of fbo
    state.viewport(0, 0, fbo->width, fbo->height);
    state.scissor(0, 0, fbo->width, fbo->height);
    state.clearColor(0.0f, 0.0f, 0.0f, 0.0f);
    state.clearStencil(0);
    state.clearDepth(0.0);
    state.depthMask(GL_TRUE);

    GL_CHECK(glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
    state.depthMask(GL_FALSE);
    state.viewport(0, 0, renderWidth, renderHeight);
    state.scissor(0, 0, renderWidth, renderHeight);

    for (auto& p : tasks) p->run(state);

#if defined(THORVG_GL_TARGET_GLES)
    // only OpenGLES has tiled base framebuffer and discard function
    GLenum attachments[2] = {GL_STENCIL_ATTACHMENT, GL_DEPTH_ATTACHMENT };
    GL_CHECK(glInvalidateFramebuffer(GL_FRAMEBUFFER, 2, attachments));
#endif
    // reset scissor box
    state.scissor(0, 0, fbo->width, fbo->height);
    onResolve(state);
}


void GlComposeTask::onResolve(GlStateCache& state)
{
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, getSelfFbo());
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, getResolveFboId());
    GL_CHECK(glBlitFramebuffer(0, 0, renderWidth, renderHeight, 0, 0, renderWidth, renderHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST));
}

/************************************************************************/
/* GlBlitTask Class Implementation                                      */
/************************************************************************/

void GlBlitTask::run(GlStateCache& state)
{
    GlComposeTask::run(state);

    state.bindFramebuffer(GL_FRAMEBUFFER, targetFbo);
    state.viewport(targetViewport.x(), targetViewport.y(), targetViewport.w(), targetViewport.h());

    if (clearBuffer) {
        state.clearColor(0.0f, 0.0f, 0.0f, 0.0f);
        GL_CHECK(glClear(GL_COLOR_BUFFER_BIT));
    }

    state.disable(GL_DEPTH_TEST);
    state.enable(GL_BLEND);

    GlRenderTask::run(state);
}


/************************************************************************/
/* GlDrawBlitTask Class Implementation                                  */
/************************************************************************/

void GlDrawBlitTask::run(GlStateCache& state)
{
    if (prevTask) prevTask->run(state);

    GlComposeTask::run(state);

    state.bindFramebuffer(GL_FRAMEBUFFER, targetFbo);
    state.viewport(0, 0, parentWidth, parentHeight);
    state.scissor(0, 0, parentWidth, parentHeight);

    GlRenderTask::run(state);
}


/************************************************************************/
/* GlSceneBlendTask Class Implementation                                  */
/************************************************************************/

void GlSceneBlendTask::run(GlStateCache& state)
{
    GlComposeTask::run(state);

    const auto width = srcFbo->width;
    const auto height = srcFbo->height;
    if (width <= 0 || height <= 0) return;

    const auto& vp = viewport;

#if defined(THORVG_GL_TARGET_GL)
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, targetFbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo->resolvedFbo);
    state.viewport(0, 0, dstCopyFbo->width, dstCopyFbo->height);
    state.scissor(0, 0, dstCopyFbo->width, dstCopyFbo->height);
    GL_CHECK(glBlitFramebuffer(vp.xMin, vp.yMin, vp.xMax, vp.yMax, 0, 0, vp.w(), vp.h(), GL_COLOR_BUFFER_BIT, GL_LINEAR));
#else // TODO: create partial buffer when MSAA is disabled
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo->resolvedFbo);
    if (vp.xMin != 0 || vp.yMin != 0 || dstCopyFbo->width != static_cast<uint32_t>(vp.w()) || dstCopyFbo->height != static_cast<uint32_t>(vp.h())) clearColorTarget(state, dstCopyFbo->width, dstCopyFbo->height);
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, srcFbo->fbo);
    state.viewport(0, 0, width, height);
    state.scissor(vp.xMin, vp.yMin, vp.w(), vp.h());
    GL_CHECK(glBlitFramebuffer(vp.xMin, vp.yMin, vp.xMax, vp.yMax, vp.xMin, vp.yMin, vp.xMax, vp.yMax, GL_COLOR_BUFFER_BIT, GL_NEAREST));
#endif

    state.bindFramebuffer(GL_FRAMEBUFFER, targetFbo);
    state.viewport(0, 0, parentWidth, parentHeight);
    state.scissor(0, 0, parentWidth, parentHeight);

    state.disable(GL_DEPTH_TEST);
    state.disable(GL_BLEND);
    GlRenderTask::run(state);
    state.enable(GL_BLEND);
    state.enable(GL_DEPTH_TEST);
}


/************************************************************************/
/* GlClipTask Class Implementation                                      */
/************************************************************************/

void GlClipTask::run(GlStateCache& state)
{
    state.enable(GL_STENCIL_TEST);
    state.colorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    // draw clip path as normal stencil mask
    state.stencilFuncSeparate(GL_FRONT, GL_ALWAYS, 0x1, 0xFF);
    state.stencilOpSeparate(GL_FRONT, GL_KEEP, GL_KEEP, GL_INCR_WRAP);

    state.stencilFuncSeparate(GL_BACK, GL_ALWAYS, 0x1, 0xFF);
    state.stencilOpSeparate(GL_BACK, GL_KEEP, GL_KEEP, GL_DECR_WRAP);

    clipTask->run(state);

    // draw clip mask
    state.depthMask(GL_TRUE);
    state.stencilFunc(GL_EQUAL, 0x0, 0xFF);
    state.stencilOp(GL_REPLACE, GL_KEEP, GL_REPLACE);

    maskTask->run(state);

    state.colorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    state.depthMask(GL_FALSE);
    state.disable(GL_STENCIL_TEST);
}


void GlClipTask::normalizeDrawDepth(int32_t maxDepth)
{
    clipTask->normalizeDrawDepth(maxDepth);
    maskTask->normalizeDrawDepth(maxDepth);
}

/************************************************************************/
/* GlDirectBlendTask Class Implementation                               */
/************************************************************************/

void GlDirectBlendTask::run(GlStateCache& state)
{
    auto width = copyRegion.w();
    auto height = copyRegion.h();
    if (width <= 0 || height <= 0) return;

    auto x = copyRegion.sx();
    auto y = copyRegion.sy();
    const auto fboW = dstFbo->width;
    const auto fboH = dstFbo->height;
    if (fboW <= 0 || fboH <= 0) return;

    state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo->resolvedFbo);

#if defined(THORVG_GL_TARGET_GL)
    state.viewport(0, 0, width, height);
    state.scissor(0, 0, width, height);
    GL_CHECK(glBlitFramebuffer(x, y, x + width, y + height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_LINEAR));
#else // TODO: create partial buffer when MSAA is disabled
    if (x != 0 || y != 0 || dstCopyFbo->width != static_cast<uint32_t>(width) || dstCopyFbo->height != static_cast<uint32_t>(height)) clearColorTarget(state, dstCopyFbo->width, dstCopyFbo->height);
    state.viewport(0, 0, fboW, fboH);
    state.scissor(x, y, width, height);
    GL_CHECK(glBlitFramebuffer(x, y, x + width, y + height, x, y, x + width, y + height, GL_COLOR_BUFFER_BIT, GL_NEAREST));
#endif
    state.bindFramebuffer(GL_FRAMEBUFFER, dstFbo->fbo);
    const auto& dstVp = dstFbo->viewport;
    state.viewport(0, 0, dstVp.w(), dstVp.h());

    state.disable(GL_BLEND);
    GlRenderTask::run(state);
    state.enable(GL_BLEND);
}


/************************************************************************/
/* GlComplexBlendTask Class Implementation                              */
/************************************************************************/

void GlComplexBlendTask::run(GlStateCache& state)
{
    composeTask->run(state);

    const auto width = dstFbo->width;
    const auto height = dstFbo->height;
    if (width <= 0 || height <= 0) return;

    state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo->resolvedFbo);

    const auto& vp = viewport;

#if defined(THORVG_GL_TARGET_GL)
    const auto& dstVp = dstFbo->viewport;
    // copy the current fbo to the dstCopyFbo
    state.viewport(0, 0, dstVp.w(), dstVp.h());
    state.scissor(0, 0, dstVp.w(), dstVp.h());
    GL_CHECK(glBlitFramebuffer(vp.xMin, vp.yMin, vp.xMax, vp.yMax, 0, 0, vp.w(), vp.h(), GL_COLOR_BUFFER_BIT, GL_LINEAR));
#else // TODO: create partial buffer when MSAA is disabled
    if (vp.xMin != 0 || vp.yMin != 0 || dstCopyFbo->width != static_cast<uint32_t>(vp.w()) || dstCopyFbo->height != static_cast<uint32_t>(vp.h())) clearColorTarget(state, dstCopyFbo->width, dstCopyFbo->height);
    state.viewport(0, 0, width, height);
    state.scissor(vp.xMin, vp.yMin, vp.w(), vp.h());
    GL_CHECK(glBlitFramebuffer(vp.xMin, vp.yMin, vp.xMax, vp.yMax, vp.xMin, vp.yMin, vp.xMax, vp.yMax, GL_COLOR_BUFFER_BIT, GL_NEAREST));
#endif

    state.bindFramebuffer(GL_FRAMEBUFFER, dstFbo->fbo);

    state.enable(GL_STENCIL_TEST);
    state.colorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    state.stencilFuncSeparate(GL_FRONT, GL_ALWAYS, 0x0, 0xFF);
    state.stencilOpSeparate(GL_FRONT, GL_KEEP, GL_KEEP, GL_INCR_WRAP);

    state.stencilFuncSeparate(GL_BACK, GL_ALWAYS, 0x0, 0xFF);
    state.stencilOpSeparate(GL_BACK, GL_KEEP, GL_KEEP, GL_DECR_WRAP);

    stencilTask->run(state);

    state.colorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    state.stencilFunc(GL_NOTEQUAL, 0x0, 0xFF);
    state.stencilOp(GL_REPLACE, GL_KEEP, GL_REPLACE);

    state.disable(GL_BLEND);

    GlRenderTask::run(state);

    state.disable(GL_STENCIL_TEST);
    state.enable(GL_BLEND);
}


void GlComplexBlendTask::normalizeDrawDepth(int32_t maxDepth)
{
    stencilTask->normalizeDrawDepth(maxDepth);
    GlRenderTask::normalizeDrawDepth(maxDepth);
}

/************************************************************************/
/* GlGaussianBlurTask Class Implementation                              */
/************************************************************************/

void GlGaussianBlurTask::run(GlStateCache& state)
{
    const auto width = dstFbo->width;
    const auto height = dstFbo->height;

    state.viewport(0, 0, width, height);
    state.scissor(0, 0, width, height);
    // we need to make a full copy of dst to intermediate buffers to be sure that they don’t contain prev data.
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo0->resolvedFbo);
    GL_CHECK(glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST));
    state.bindFramebuffer(GL_FRAMEBUFFER, dstFbo->fbo);

    state.disable(GL_BLEND);
    state.depthFunc(GL_ALWAYS);
    if (effect->direction == 0) {
        state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
        state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo1->resolvedFbo);
        GL_CHECK(glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST));
        // horizontal blur
        state.bindFramebuffer(GL_FRAMEBUFFER, dstCopyFbo1->resolvedFbo);
        horzTask->setViewport(viewport);
        horzTask->addBindResource({0, dstCopyFbo0->colorTex, GlShaderUniform::SourceTexture});
        horzTask->run(state);
        // vertical blur
        state.bindFramebuffer(GL_FRAMEBUFFER, dstFbo->fbo);
        vertTask->setViewport(viewport);
        vertTask->addBindResource({0, dstCopyFbo1->colorTex, GlShaderUniform::SourceTexture});
        vertTask->run(state);
    } // horizontal
    else if (effect->direction == 1) {
        horzTask->setViewport(viewport);
        horzTask->addBindResource({0, dstCopyFbo0->colorTex, GlShaderUniform::SourceTexture});
        horzTask->run(state);
    } // vertical
    else if (effect->direction == 2) {
        vertTask->setViewport(viewport);
        vertTask->addBindResource({0, dstCopyFbo0->colorTex, GlShaderUniform::SourceTexture});
        vertTask->run(state);
    }
    state.depthFunc(GL_GREATER);
    state.enable(GL_BLEND);
}

/************************************************************************/
/* GlEffectDropShadowTask Class Implementation                          */
/************************************************************************/

void GlEffectDropShadowTask::run(GlStateCache& state)
{
    const auto width = dstFbo->width;
    const auto height = dstFbo->height;
;
    addBindResource({0, dstCopyFbo0->colorTex, GlShaderUniform::SourceTexture});
    addBindResource({1, dstCopyFbo1->colorTex, GlShaderUniform::BlurTexture});

    state.viewport(0, 0, width, height);
    state.scissor(0, 0, width, height);

    // we need to make a full copy of dst to intermediate buffers to be sure that they don’t contain prev data.
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo0->resolvedFbo);
    GL_CHECK(glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST));
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo1->resolvedFbo);
    GL_CHECK(glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST));

    state.disable(GL_BLEND);
    state.depthFunc(GL_ALWAYS);
    // when sigma is 0, no blur is applied, and the original image is used directly as the shadow.
    if (!tvg::zero(effect->sigma)) {
        // horizontal blur
        state.bindFramebuffer(GL_FRAMEBUFFER, dstCopyFbo0->resolvedFbo);
        horzTask->setViewport(viewport);
        horzTask->addBindResource({0, dstCopyFbo1->colorTex, GlShaderUniform::SourceTexture});
        horzTask->run(state);
        // vertical blur
        state.bindFramebuffer(GL_FRAMEBUFFER, dstCopyFbo1->resolvedFbo);
        vertTask->setViewport(viewport);
        vertTask->addBindResource({0, dstCopyFbo0->colorTex, GlShaderUniform::SourceTexture});
        vertTask->run(state);
        // copy original image to intermediate buffer
        state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
        state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo0->resolvedFbo);
        GL_CHECK(glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST));
    }
    // run drop shadow effect
    state.bindFramebuffer(GL_FRAMEBUFFER, dstFbo->fbo);
    GlRenderTask::run(state);
    state.depthFunc(GL_GREATER);
    state.enable(GL_BLEND);
}

/************************************************************************/
/* GlEffectTask Class Implementation                                    */
/************************************************************************/

void GlEffectTask::run(GlStateCache& state)
{
    const auto width = dstFbo->width;
    const auto height = dstFbo->height;
    // get targets handles and pass to shader
    addBindResource({0, dstCopyFbo->colorTex, GlShaderUniform::SourceTexture});

    state.viewport(0, 0, width, height);
    state.scissor(0, 0, width, height);
    // we need to make a full copy of dst to intermediate buffers to be sure that they don’t contain prev data.
    state.bindFramebuffer(GL_READ_FRAMEBUFFER, dstFbo->fbo);
    state.bindFramebuffer(GL_DRAW_FRAMEBUFFER, dstCopyFbo->resolvedFbo);
    GL_CHECK(glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST));
    state.bindFramebuffer(GL_FRAMEBUFFER, dstFbo->fbo);

    // run the single-pass effect
    state.disable(GL_BLEND);
    state.depthFunc(GL_ALWAYS);
    GlRenderTask::run(state);
    state.depthFunc(GL_GREATER);
    state.enable(GL_BLEND);
}
