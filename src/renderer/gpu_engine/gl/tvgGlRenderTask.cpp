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

void GlRenderTask::run(GlStateCache& state)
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
    state.scissor(viewport.sx(), viewport.sy(), viewport.sw(), viewport.sh());

    // setup attribute layout
    state.beginVertexLayout();
    bool hasVertexColorLayout = false;
    for (uint32_t i = 0; i < vertexLayout.count; i++) {
        const auto& layout = vertexLayout[i];
        assert(layout.arrayBufferId);
        if (layout.index == 1) hasVertexColorLayout = true;
        state.setVertexAttribPointer(layout.index, layout.size, layout.type, layout.normalized, layout.stride, layout.offset, layout.arrayBufferId);
    }
    if (useVertexColor && !hasVertexColorLayout) state.setVertexAttrib4f(1, vertexColor[0], vertexColor[1], vertexColor[2], vertexColor[3]);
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
        GL_CHECK(glDrawArrays(arrayMode, arrayOffset, indexCnt));
    } else {
        GL_CHECK(glDrawElements(GL_TRIANGLES, indexCnt, GL_UNSIGNED_INT, reinterpret_cast<void*>(indexOffset)));
    }
}

void GlRenderTask::addVertexLayout(const GlVertexLayout& layout)
{
    assert(layout.arrayBufferId);
    vertexLayout.push(layout);
}

void GlRenderTask::setVertexColor(float r, float g, float b, float a)
{
    useVertexColor = true;
    vertexColor[0] = r;
    vertexColor[1] = g;
    vertexColor[2] = b;
    vertexColor[3] = a;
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

void GlSolidBatchTask::stage(GlStageBuffer& gpuBuffer)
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

/************************************************************************/
/* GlStencilCoverTask Class Implementation                              */
/************************************************************************/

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

GlStencilCoverTask::~GlStencilCoverTask()
{
    for (auto& item : items)
        delete (item.cover);
    for (auto& p : stencilTasks) delete (p);
    for (auto& p : coverTasks) delete (p);
    items.clear();
    stencilTasks.clear();
    coverTasks.clear();
}

void GlStencilCoverTask::stage(GlStageBuffer& gpuBuffer)
{
    if (items.empty()) return;
    stage(gpuBuffer, items.data, items.count);
    items.clear();
}

void GlStencilCoverTask::stage(GlStageBuffer& gpuBuffer, Item* batch, uint32_t count)
{
    uint32_t i = 0;
    while (i < count) {
        const auto& first = batch[i];
        uint32_t totalVerts = first.stencilBuffer->vertex.count;
        uint32_t totalIndices = first.stencilBuffer->index.count;
        auto mergedViewport = first.viewport;
        auto depth = first.drawDepth;

        uint32_t j = i + 1;
        while (j < count && batch[j].viewBounds == first.viewBounds && batch[j].viewMatrix == first.viewMatrix) {
            totalVerts += batch[j].stencilBuffer->vertex.count;
            totalIndices += batch[j].stencilBuffer->index.count;
            mergedViewport.add(batch[j].viewport);
            depth = batch[j].drawDepth;
            ++j;
        }

        Point* vDst = nullptr;
        auto vOffset = gpuBuffer.reserveVertex(totalVerts * sizeof(Point), reinterpret_cast<void**>(&vDst));
        uint32_t* iDst = nullptr;
        auto iOffset = gpuBuffer.reserveIndex(totalIndices * sizeof(uint32_t), reinterpret_cast<void**>(&iDst));

        uint32_t baseVertex = 0;
        for (uint32_t k = i; k < j; ++k) {
            const auto* buf = batch[k].stencilBuffer;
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
    while (i < count) {
        if (batch[i].cover) {
            auto cTask = batch[i].cover;
            batch[i].cover = nullptr;
            if (batch[i].hasColor) addStencilCoverSolidLayout(cTask, &gpuBuffer, batch[i].bbox, batch[i].color);
            else addStencilCoverPositionLayout(cTask, &gpuBuffer, batch[i].bbox);
            cTask->useDrawArrays = true;
            cTask->arrayMode = GL_TRIANGLES;
            cTask->arrayOffset = 0;
            cTask->indexCnt = COVER_VERTEX_COUNT;
            coverTasks.push(cTask);
            ++i;
            continue;
        }

        const auto& first = batch[i];
        auto mergedViewport = first.viewport;
        auto depth = first.drawDepth;
        uint32_t j = i + 1;
        while (j < count && !batch[j].cover && batch[j].viewBounds == first.viewBounds && batch[j].blendMethod == first.blendMethod && batch[j].viewMatrix == first.viewMatrix) {
            mergedViewport.add(batch[j].viewport);
            depth = batch[j].drawDepth;
            ++j;
        }

        auto quadCount = j - i;
        StencilCoverVertex* vDst = nullptr;
        auto vOffset = gpuBuffer.reserveAux(quadCount * COVER_VERTEX_COUNT * sizeof(StencilCoverVertex), reinterpret_cast<void**>(&vDst));
        for (uint32_t k = i; k < j; ++k) {
            writeStencilCoverSolidQuad(vDst, batch[k].bbox, batch[k].color);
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
