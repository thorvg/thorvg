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

#ifndef _TVG_GL_RENDER_TASK_H_
#define _TVG_GL_RENDER_TASK_H_

#include "tvgGlCommon.h"
#include "tvgGlProgram.h"
#include "tvgGlRenderTarget.h"
#include "tvgGlStateCache.h"

struct GlVertexLayout
{
    uint32_t index;
    uint32_t size;
    uint32_t stride;
    size_t   offset;
    GLenum type = GL_FLOAT;
    GLboolean normalized = GL_FALSE;
    // VBO supplying this attribute. ThorVG layouts must always provide it.
    GLuint arrayBufferId = 0;
};

enum struct GlBindingType
{
    kUniformBuffer,
    kTexture,
};

struct GlBindingResource
{
    GlBindingType type;
    GlShaderUniform uniform = GlShaderUniform::Count;
    GlShaderUniformBlock uniformBlock = GlShaderUniformBlock::Count;
    /**
     * Binding point index.
     * Can be a uniform buffer binding index for a uniform block
     */
    uint32_t        bindPoint = 0;
    // GL object id used by this binding: texture id for kTexture, UBO id for kUniformBuffer.
    GLuint resourceId = 0;
    uint32_t        bufferOffset = 0;
    uint32_t        bufferRange = 0;

    GlBindingResource() = default;

    GlBindingResource(uint32_t index, GlShaderUniformBlock block, GLuint uniformBufferId, uint32_t offset, uint32_t range) :
        type(GlBindingType::kUniformBuffer), uniformBlock(block), bindPoint(index), resourceId(uniformBufferId), bufferOffset(offset), bufferRange(range) {}

    GlBindingResource(uint32_t bindPoint, GLuint textureId, GlShaderUniform uniform) :
        type(GlBindingType::kTexture), uniform(uniform), bindPoint(bindPoint), resourceId(textureId) {}
};

struct GlRenderTask
{
    GlRenderTask(GlProgram* program, BlendMethod blendMethod = BlendMethod::Normal) :
        program(program), blendMethod(blendMethod) {}

    virtual ~GlRenderTask() = default;
    virtual void stage(GlStageBuffer&) {}
    virtual void run(GlStateCache& state) { draw(state, viewport); }

    void draw(GlStateCache& state, const RenderRegion& scissor);

    void addVertexLayout(const GlVertexLayout& layout);
    void setVertexColor(const RenderColor& color)
    {
        vertexColor = color;
        useVertexColor = true;
    }
    void addBindResource(const GlBindingResource& binding);
    void bindImage(GLuint texture, uint8_t opacity);
    void setDrawRange(uint32_t offset, uint32_t count);
    void setViewport(const RenderRegion& viewport);
    void setDrawDepth(int32_t depth) { drawDepth = static_cast<float>(depth); }
    void setViewMatrix(const Matrix& matrix)
    {
        viewMatrix = matrix;
        useViewMatrix = true;
    }
    virtual void normalizeDrawDepth(int32_t maxDepth) { drawDepth /= static_cast<float>(maxDepth); }

    GlProgram* program;
    float drawDepth = 0.f;
    RenderRegion viewport = {};
    uint32_t indexCnt = 0;
    uint32_t indexOffset = 0;
    Array<GlVertexLayout> vertexLayout;
    Array<GlBindingResource> bindResources;
    Matrix viewMatrix = {};
    RenderColor vertexColor = {};
    int16_t imageOpacity = -1;  // Negative when no constant opacity is needed.
    bool useViewMatrix = false;
    bool useVertexColor = false;
    bool useDrawArrays = false;
    BlendMethod blendMethod = BlendMethod::Normal;
};

struct GlBatchTask : GlRenderTask
{
    struct Item
    {
        const GlGeometry* geometry;
        RenderColor color;
    };

    GlBatchTask(GlProgram* program, const GpuBatch& batch, const Item& first) :
        GlRenderTask(program, batch.blend), first(first), image(batch.type == GpuBatch::Image) {}

    void append(const Item& item, const GpuBatchScheduler::Slot& slot);
    void stage(GlStageBuffer& gpuBuffer) override;
    void run(GlStateCache& state) override;

private:
    Item first;
    Array<Item> items;
    uint32_t vertexCount = 0;
    bool image;
};

struct GlStencilCoverTask : GlRenderTask
{
    struct Item
    {
        const GlGeometryBuffer* stencilBuffer;
        GlRenderTask* cover = nullptr;
        Matrix viewMatrix;
        RenderRegion bbox;
        RenderRegion viewport;
        RenderRegion viewBounds;
        int32_t drawDepth;
        RenderColor color = {};
        BlendMethod blendMethod;
        bool hasColor = false;

        Item(int32_t depth, BlendMethod blend) : drawDepth(depth), blendMethod(blend) {}
    };

    GlStencilCoverTask(GlProgram* stencilProgram, GlProgram* colorProgram, GlStencilMode mode) :
        GlRenderTask(nullptr), stencilProgram(stencilProgram), colorProgram(colorProgram), stencilMode(mode) {}
    ~GlStencilCoverTask() override;

    void stage(GlStageBuffer& gpuBuffer) override;
    void stage(GlStageBuffer& gpuBuffer, const Item* batch, uint32_t count);
    void run(GlStateCache& state) override;
    void normalizeDrawDepth(int32_t maxDepth) override;

    Array<Item> items;
    Array<GlRenderTask*> stencilTasks;
    Array<GlRenderTask*> coverTasks;
    GlProgram* stencilProgram = nullptr;
    GlProgram* colorProgram = nullptr;
    GlStencilMode stencilMode;
};

struct GlComposeTask : GlRenderTask
{
    GlComposeTask(GlProgram* program, GLuint target, GlRenderTarget* fbo, Array<GlRenderTask*>&& tasks);
    ~GlComposeTask();

    void run(GlStateCache& state) override;
    void onResolve(GlStateCache& state);
    void setRenderSize(uint32_t width, uint32_t height)
    {
        renderWidth = width;
        renderHeight = height;
    }
    GLuint getSelfFbo() { return fbo->fbo; }
    GLuint getResolveFboId() { return fbo->resolvedFbo; }

    GLuint targetFbo;
    GlRenderTarget* fbo;
    Array<GlRenderTask*> tasks;
    uint32_t renderWidth = 0;
    uint32_t renderHeight = 0;
    bool clearBuffer = true;
};

struct GlBlitTask : GlComposeTask
{
    GlBlitTask(GlProgram* program, GLuint target, GlRenderTarget* fbo, Array<GlRenderTask*>&& tasks) :
        GlComposeTask(program, target, fbo, std::move(tasks)), colorTex(fbo->colorTex) {}

    void run(GlStateCache& state) override;

    GLuint colorTex;
    RenderRegion targetViewport = {};
};

struct GlDrawBlitTask : GlComposeTask
{

    GlDrawBlitTask(GlProgram* program, GLuint target, GlRenderTarget* fbo, Array<GlRenderTask*>&& tasks) :
        GlComposeTask(program, target, fbo, std::move(tasks)) {}
    ~GlDrawBlitTask() { delete (prevTask); }

    void setParentSize(uint32_t width, uint32_t height)
    {
        parentWidth = width;
        parentHeight = height;
    }

    void run(GlStateCache& state) override;

    GlRenderTask* prevTask = nullptr;
    uint32_t parentWidth = 0;
    uint32_t parentHeight = 0;
};

struct GlSceneBlendTask : GlComposeTask
{
    GlSceneBlendTask(GlProgram* program, GLuint target, GlRenderTarget* fbo, Array<GlRenderTask*>&& tasks) :
        GlComposeTask(program, target, fbo, std::move(tasks)) {}

    void setParentSize(uint32_t width, uint32_t height)
    {
        parentWidth = width;
        parentHeight = height;
    }

    void run(GlStateCache& state) override;

    GlRenderTarget* srcFbo = nullptr;
    GlRenderTarget* dstCopyFbo = nullptr;
    uint32_t parentWidth = 0;
    uint32_t parentHeight = 0;
};

struct GlClipTask : GlRenderTask
{
    GlClipTask(GlRenderTask* clip, GlRenderTask* mask) :
        GlRenderTask(nullptr), clipTask(clip), maskTask(mask) {}
    ~GlClipTask()
    {
        delete (clipTask);
        delete (maskTask);
    }

    void run(GlStateCache& state) override;
    void normalizeDrawDepth(int32_t maxDepth) override;

    GlRenderTask* clipTask;
    GlRenderTask* maskTask;
};

struct GlDirectBlendTask : GlRenderTask
{
    GlDirectBlendTask(GlProgram* program, GlRenderTarget* dstFbo, GlRenderTarget* dstCopyFbo, const RenderRegion& copyRegion) :
        GlRenderTask(program), dstFbo(dstFbo), dstCopyFbo(dstCopyFbo), copyRegion(copyRegion) {}

    void run(GlStateCache& state) override;

    GlRenderTarget* dstFbo;
    GlRenderTarget* dstCopyFbo;
    RenderRegion copyRegion;
};

struct GlComplexBlendTask : GlRenderTask
{
    GlComplexBlendTask(GlProgram* program, GlRenderTarget* dstFbo, GlRenderTarget* dstCopyFbo, GlRenderTask* stencilTask, GlComposeTask* composeTask) :
        GlRenderTask(program), dstFbo(dstFbo), dstCopyFbo(dstCopyFbo), stencilTask(stencilTask), composeTask(composeTask) {}
    ~GlComplexBlendTask()
    {
        delete (stencilTask);
        delete (composeTask);
    }

    void run(GlStateCache& state) override;
    void normalizeDrawDepth(int32_t maxDepth) override;

    GlRenderTarget* dstFbo;
    GlRenderTarget* dstCopyFbo;
    GlRenderTask* stencilTask;
    GlComposeTask* composeTask;
};

struct GlGaussianBlurTask : GlRenderTask
{
    GlGaussianBlurTask(GlRenderTarget* dstFbo, GlRenderTarget* dstCopyFbo0, GlRenderTarget* dstCopyFbo1) :
        GlRenderTask(nullptr), dstFbo(dstFbo), dstCopyFbo0(dstCopyFbo0), dstCopyFbo1(dstCopyFbo1){};

    ~GlGaussianBlurTask()
    {
        delete (horzTask);
        delete (vertTask);
    };

    void run(GlStateCache& state) override;

    GlRenderTask* horzTask;
    GlRenderTask* vertTask;
    RenderEffectGaussianBlur* effect;
    GlRenderTarget* dstFbo;
    GlRenderTarget* dstCopyFbo0;
    GlRenderTarget* dstCopyFbo1;
};

struct GlEffectDropShadowTask : GlRenderTask
{
    GlEffectDropShadowTask(GlProgram* program, GlRenderTarget* dstFbo, GlRenderTarget* dstCopyFbo0, GlRenderTarget* dstCopyFbo1) :
        GlRenderTask(program), dstFbo(dstFbo), dstCopyFbo0(dstCopyFbo0), dstCopyFbo1(dstCopyFbo1){};
    ~GlEffectDropShadowTask()
    {
        delete (horzTask);
        delete (vertTask);
    };

    void run(GlStateCache& state) override;

    GlRenderTask* horzTask;
    GlRenderTask* vertTask;
    RenderEffectDropShadow* effect;
    GlRenderTarget* dstFbo;
    GlRenderTarget* dstCopyFbo0;
    GlRenderTarget* dstCopyFbo1;
};

struct GlEffectTask : GlRenderTask
{
    GlEffectTask(GlProgram* program, GlRenderTarget* dstFbo, GlRenderTarget* dstCopyFbo) :
        GlRenderTask(program), dstFbo(dstFbo), dstCopyFbo(dstCopyFbo) {};

    void run(GlStateCache& state) override;

    GlRenderTarget* dstFbo;
    GlRenderTarget* dstCopyFbo;
};

#endif /* _TVG_GL_RENDER_TASK_H_ */
