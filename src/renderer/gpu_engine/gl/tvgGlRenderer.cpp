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

#include "tvgGlCommon.h"
#include "tvgGlRenderer.h"
#include "tvgGlGpuBuffer.h"
#include "tvgGlRenderTask.h"
#include "tvgRender.h"

/************************************************************************/
/* Internal Class Implementation                                        */
/************************************************************************/


static int32_t _rendererCnt = -1;
static StrictKey _rendererMtx;

constexpr uint32_t GlRenderer::RECT_INDEX[];

bool GlDrawable::prepare(RenderUpdateFlag& updateFlags, const Point& viewSize, uint8_t opacity, bool clipper)
{
    // Defer updates while transparent.
    if (opacity == 0 && !clipper) {
        this->opacity = 0;
        flags |= updateFlags;
        return true;
    }
    updateFlags |= flags;
    flags = RenderUpdateFlag::None;
    if (updateFlags == RenderUpdateFlag::None) return true;
    size = viewSize;
    return false;
}

void GlImage::destroy(GlRenderer& renderer)
{
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    renderer.coverageAtlas.retire(clipCoverage.region);
    renderer.coverageImages.remove(this);
#endif
    if (texId && (stamp == renderer.textures.stamp))
        renderer.disposeTexture(renderer.textures.release(surface, filter, texId));
}


void GlRenderer::disposeTexture(GLuint texId)
{
    if (!texId) return;
    ScopedLock lock(mDisposed.key);
    mDisposed.textures.push(texId);
}

void GlRenderer::clearDisposes()
{
    if (mDisposed.textures.count > 0) {
        GL_CHECK(glDeleteTextures(mDisposed.textures.count, mDisposed.textures.data));
        mDisposed.textures.clear();
    }

    for (auto& p : mRenderPassStack) delete (p);
    mRenderPassStack.clear();
    mSolidBatch.clear();
#ifndef THORVG_ANALYTIC_AA_SUPPORT
    mStencilCoverBatch.clear();
#endif
}


void GlRenderer::flush()
{
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    doneCoverage();
    INLIST_FOREACH(coverageShapes, shape) {
        for (auto coverage : {&shape->fillCoverage, &shape->strokeCoverage}) {
            coverage->region = {};
            coverage->runCount = 0;
        }
    }
    INLIST_FOREACH(coverageImages, image) image->clipCoverage.region = {};
    coverageAtlas.clear(mStateCache);
#endif
    clearDisposes();

    mRootTarget.reset();

    for (auto& p : mComposePool) delete (p);
    mComposePool.clear();

    for (auto& p : mBlendPool) delete (p);
    mBlendPool.clear();

    for (auto& p : mComposeStack) delete (p);
    mComposeStack.clear();
}


bool GlRenderer::currentContext()
{
#if defined(__EMSCRIPTEN__)
    const auto targetContext = reinterpret_cast<EMSCRIPTEN_WEBGL_CONTEXT_HANDLE>(mContext);
    if (emscripten_webgl_get_current_context() == targetContext) return true;
    return emscripten_webgl_make_context_current(targetContext) == 0;
#elif defined(_WIN32) && !defined(__CYGWIN__) && defined(THORVG_GL_TARGET_GL)
    if (tvgWglGetCurrentContext() == static_cast<HGLRC>(mContext)) return true;
    return (bool) tvgWglMakeCurrent((HDC)mSurface, static_cast<HGLRC>(mContext));
#elif defined(THORVG_GL_TARGET_GLES)
    if (tvgEglGetCurrentContext() == static_cast<EGLContext>(mContext)) return true;
    if (mDisplay && mSurface) return (bool) tvgEglMakeCurrent((EGLDisplay)mDisplay, (EGLSurface)mSurface, (EGLSurface)mSurface, (EGLContext)mContext);
#endif
    TVGLOG("GL_ENGINE", "Maybe missing currentContext()?");
    return true;
}


GlRenderer::GlRenderer() : mEffect(GlEffect(&mGpuBuffer))
{
}


GlRenderer::~GlRenderer()
{
    if (mContext) currentContext();
    flush();
    textures.clear();
    mPrograms.release();

    _rendererMtx.lock();
    --_rendererCnt;
    _rendererMtx.unlock();
}


RenderRegion GlRenderer::viewportRegion(const RenderRegion& vp, const RenderRegion& bbox)
{
    auto x = bbox.sx() - vp.sx();
    auto y = bbox.sy() - vp.sy();
    auto w = bbox.sw();
    auto h = bbox.sh();
    auto yGl = vp.sh() - y - h;

    return {x, yGl, x + w, yGl + h};
}


GlRenderTask* GlRenderer::createPrimitiveTask(GlPrograms::Type type, GlBlendSource source, const RenderRegion& viewRegion, GlRenderTarget*& dstCopyFbo)
{
    dstCopyFbo = nullptr;

    if (nativeBlend(mBlendMethod)) return new GlRenderTask(mPrograms[type], mBlendMethod);

    if (mBlendPool.empty()) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));
#if defined(THORVG_GL_TARGET_GL) || defined(THORVG_ANALYTIC_AA_SUPPORT)
    dstCopyFbo = mBlendPool[0]->getRenderTarget(viewRegion);
#else
    dstCopyFbo = mBlendPool[0]->getRenderTarget(currentPass()->getViewport());
#endif

    auto program = mPrograms.blend(mBlendMethod, source);
    return new GlDirectBlendTask(program, currentPass()->fbo, dstCopyFbo, viewRegion);
}

void GlRenderer::bindBlendTarget(GlRenderTask* task, const GlRenderTarget* dstCopyFbo, const RenderRegion& viewRegion, uint32_t binding)
{
    if (!dstCopyFbo) return;

#if defined(THORVG_GL_TARGET_GL) || defined(THORVG_ANALYTIC_AA_SUPPORT)
    float region[] = {float(viewRegion.sx()), float(viewRegion.sy()), float(dstCopyFbo->width), float(dstCopyFbo->height)};
#else
    float region[] = {0.0f, 0.0f, float(dstCopyFbo->width), float(dstCopyFbo->height)};
#endif
    task->addBindResource(GlBindingResource{
        binding,
        GlShaderUniformBlock::BlendRegion,
        mGpuBuffer.getBufferId(),
        mGpuBuffer.push(region, 4 * sizeof(float), true),
        4 * sizeof(float),
    });
    task->addBindResource(GlBindingResource{0, dstCopyFbo->colorTex, GlShaderUniform::DestinationTexture});
}


GlRenderPass* GlRenderer::currentPass()
{
    if (mRenderPassStack.empty()) return nullptr;
    return mRenderPassStack.last();
}


bool GlRenderer::beginComplexBlending(const RenderRegion& vp, RenderRegion bounds)
{
    if (nativeBlend(mBlendMethod) || vp.invalid()) return false;

    bounds.intersect(vp);
    if (bounds.invalid()) return false;

    if (mBlendPool.empty()) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));

    auto blendFbo = mBlendPool[0]->getRenderTarget(bounds);

    mRenderPassStack.push(new GlRenderPass(blendFbo));

    return true;
}

void GlRenderer::endBlendingCompose(GlRenderTask* stencilTask)
{
    auto blendPass = mRenderPassStack.pick();
    blendPass->setDrawDepth(currentPass()->nextDrawDepth());

    auto composeTask = blendPass->endRenderPass<GlComposeTask>(nullptr, currentPass()->getFboId());

    const auto& vp = blendPass->getViewport();
    if (mBlendPool.count < 2) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));
#if defined(THORVG_GL_TARGET_GL) || defined(THORVG_ANALYTIC_AA_SUPPORT)
    auto dstCopyFbo = mBlendPool[1]->getRenderTarget(vp);
#else
    auto dstCopyFbo = mBlendPool[1]->getRenderTarget(currentPass()->getViewport());
#endif

    auto x = vp.sx();
    auto y = currentPass()->getViewport().sh() - vp.sy() - vp.sh();
    stencilTask->setViewport({x, y, x + vp.sw(), y + vp.sh()});

    stencilTask->setDrawDepth(currentPass()->nextDrawDepth());
    stencilTask->setViewMatrix(currentPass()->getViewMatrix());

    auto program = mPrograms.blend(mBlendMethod, GlBlendSource::Image);
    auto task = new GlComplexBlendTask(program, currentPass()->fbo, dstCopyFbo, stencilTask, composeTask);
    prepareCmpTask(task, vp, blendPass->getFboWidth(), blendPass->getFboHeight());
    task->setDrawDepth(currentPass()->nextDrawDepth());

#if !defined(THORVG_GL_TARGET_GL) && !defined(THORVG_ANALYTIC_AA_SUPPORT)
    float region[] = {0.0f, 0.0f, float(dstCopyFbo->width), float(dstCopyFbo->height)};
    task->addBindResource(GlBindingResource{
        0,
        GlShaderUniformBlock::BlendRegion,
        mGpuBuffer.getBufferId(),
        mGpuBuffer.push(region, 4 * sizeof(float), true),
        4 * sizeof(float),
    });
#endif

    // src and dst texture
    task->addBindResource(GlBindingResource{1, blendPass->fbo->colorTex, GlShaderUniform::SourceTexture});
    task->addBindResource(GlBindingResource{2, dstCopyFbo->colorTex, GlShaderUniform::DestinationTexture});

    currentPass()->addRenderTask(task);

    delete(blendPass);
}


void GlRenderer::prepareBlitTask(GlBlitTask* task)
{
    prepareCmpTask(task, {0, 0, int32_t(surface.w), int32_t(surface.h)}, surface.w, surface.h);
    task->addBindResource(GlBindingResource{0, task->colorTex, GlShaderUniform::SourceTexture});
}


void GlRenderer::prepareCmpTask(GlRenderTask* task, const RenderRegion& vp, uint32_t cmpWidth, uint32_t cmpHeight)
{
    const auto& passVp = currentPass()->getViewport();
    
    auto taskVp = vp;
    taskVp.intersect(passVp);

    auto x = taskVp.sx() - passVp.sx();
    auto y = taskVp.sy() - passVp.sy();
    auto w = taskVp.sw();
    auto h = taskVp.sh();

    float rw = static_cast<float>(passVp.w());
    float rh = static_cast<float>(passVp.h());

    float l = static_cast<float>(x);
    float t = static_cast<float>(rh - y);
    float r = static_cast<float>(x + w);
    float b = static_cast<float>(rh - y - h);

    // map vp ltrp to -1:1
    float left = (l / rw) * 2.f - 1.f;
    float top = (t / rh) * 2.f - 1.f;
    float right = (r / rw) * 2.f - 1.f;
    float bottom = (b / rh) * 2.f - 1.f;

    float uw = static_cast<float>(w) / static_cast<float>(cmpWidth);
    float uh = static_cast<float>(h) / static_cast<float>(cmpHeight);

    float vertices[4*4] {
        left, top,     0.f, uh,  // left top point
        left, bottom,  0.f, 0.f, // left bottom point
        right, top,    uw, uh,   // right top point
        right, bottom, uw, 0.f   // right bottom point
    };
    uint32_t vertexOffset = mGpuBuffer.push(vertices, sizeof(vertices));
    uint32_t indexOffset = mGpuBuffer.pushIndex((void*)RECT_INDEX, sizeof(RECT_INDEX));

    task->addVertexLayout(GlVertexLayout{0, 2, 4 * sizeof(float), vertexOffset, GL_FLOAT, GL_FALSE, mGpuBuffer.getBufferId()});
    task->addVertexLayout(GlVertexLayout{1, 2, 4 * sizeof(float), vertexOffset + 2 * sizeof(float), GL_FLOAT, GL_FALSE, mGpuBuffer.getBufferId()});
    task->setDrawRange(indexOffset, RECT_INDEX_COUNT);
    y = (passVp.sh() - y - h);
    task->setViewport({x, y, x + w, y + h});
}


void GlRenderer::endRenderPass(RenderCompositor* cmp)
{
    auto glCmp = static_cast<GlCompositor*>(cmp);

    // setup masking and blending render pass configurations
    if ((glCmp->flags & (tvg::Blending | tvg::Masking)) == (tvg::Blending | tvg::Masking)) {
        // rearrange render tree
        auto selfPass = mRenderPassStack.pick();
        auto prevPass = mRenderPassStack.pick();
        auto maskPass = mRenderPassStack.pick();
        mRenderPassStack.push(prevPass);
        mRenderPassStack.push(maskPass);
        mRenderPassStack.push(selfPass);
        // setup composition properties
        auto prevCompose = mComposeStack.last();
        auto opacity = glCmp->opacity;
        auto blendMethod = glCmp->blendMethod;
        // self scene task must be masked but not blended
        glCmp->method = prevCompose->method;
        glCmp->opacity = 255;
        glCmp->blendMethod = BlendMethod::Normal;
        // prev scene task must be blended but not masked
        prevCompose->method = MaskMethod::None;
        prevCompose->opacity = opacity;
        prevCompose->blendMethod = blendMethod;
    };

    if (cmp->method != MaskMethod::None) {
        auto selfPass = mRenderPassStack.pick();
        // mask is pushed first
        auto maskPass = mRenderPassStack.pick();

        auto program = mPrograms.mask(cmp->method);
        if (program && !selfPass->isEmpty() && !maskPass->isEmpty()) {
            auto prev_task = maskPass->endRenderPass<GlComposeTask>(nullptr, currentPass()->getFboId());
            prev_task->setDrawDepth(currentPass()->nextDrawDepth());
            prev_task->setRenderSize(glCmp->bbox.w(), glCmp->bbox.h());
            prev_task->setViewport(glCmp->bbox);

            auto composeTask = selfPass->endRenderPass<GlDrawBlitTask>(program, currentPass()->getFboId());
            composeTask->setRenderSize(glCmp->bbox.w(), glCmp->bbox.h());
            composeTask->prevTask = prev_task;

            prepareCmpTask(composeTask, glCmp->bbox, selfPass->getFboWidth(), selfPass->getFboHeight());

            composeTask->addBindResource(GlBindingResource{0, selfPass->getTextureId(), GlShaderUniform::SourceTexture});
            composeTask->addBindResource(GlBindingResource{1, maskPass->getTextureId(), GlShaderUniform::MaskTexture});

            composeTask->setDrawDepth(currentPass()->nextDrawDepth());
            composeTask->setParentSize(currentPass()->getViewport().w(), currentPass()->getViewport().h());
            currentPass()->addRenderTask(composeTask);
        }
        delete(selfPass);
        delete(maskPass);
    } else if (!nativeBlend(glCmp->blendMethod)) {
        auto renderPass = mRenderPassStack.pick();
        if (!renderPass->isEmpty()) {
            if (mBlendPool.count < 1) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));
            if (mBlendPool.count < 2) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));
#if defined(THORVG_GL_TARGET_GL) || defined(THORVG_ANALYTIC_AA_SUPPORT)
            auto dstCopyFbo = mBlendPool[1]->getRenderTarget(renderPass->getViewport());
#else
            auto dstCopyFbo = mBlendPool[1]->getRenderTarget(currentPass()->getViewport());
#endif
            uint32_t info[4] = {cmp->opacity, 0, 0, 0};

            auto program = mPrograms.blend(glCmp->blendMethod, GlBlendSource::Scene);
            auto task = renderPass->endRenderPass<GlSceneBlendTask>(program, currentPass()->getFboId());
            task->dstCopyFbo = dstCopyFbo;
            task->setRenderSize(glCmp->bbox.w(), glCmp->bbox.h());
            prepareCmpTask(task, glCmp->bbox, renderPass->getFboWidth(), renderPass->getFboHeight());
            task->setDrawDepth(currentPass()->nextDrawDepth());
#if !defined(THORVG_GL_TARGET_GL) && !defined(THORVG_ANALYTIC_AA_SUPPORT)
            float region[] = {0.0f, 0.0f, float(dstCopyFbo->width), float(dstCopyFbo->height)};
            task->addBindResource(GlBindingResource{
                1,
                GlShaderUniformBlock::BlendRegion,
                mGpuBuffer.getBufferId(),
                mGpuBuffer.push(region, 4 * sizeof(float), true),
                4 * sizeof(float),
            });
#endif
            // info
            task->addBindResource(GlBindingResource{0, GlShaderUniformBlock::ColorInfo, mGpuBuffer.getBufferId(), mGpuBuffer.push(info, sizeof(info), true), sizeof(info)});
            // textures
            task->addBindResource(GlBindingResource{0, renderPass->getTextureId(), GlShaderUniform::SourceTexture});
            task->addBindResource(GlBindingResource{1, dstCopyFbo->colorTex, GlShaderUniform::DestinationTexture});
            task->setParentSize(currentPass()->getViewport().w(), currentPass()->getViewport().h());
            currentPass()->addRenderTask(std::move(task));
        }
        delete(renderPass);
    } else {
        auto renderPass = mRenderPassStack.pick();
        if (!renderPass->isEmpty()) {
            auto task = renderPass->endRenderPass<GlDrawBlitTask>(mPrograms[GlPrograms::Image], currentPass()->getFboId());
            task->blendMethod = glCmp->blendMethod;
            task->setRenderSize(glCmp->bbox.w(), glCmp->bbox.h());
            prepareCmpTask(task, glCmp->bbox, renderPass->getFboWidth(), renderPass->getFboHeight());
            task->setDrawDepth(currentPass()->nextDrawDepth());
            task->setViewMatrix(tvg::identity());

            task->imageOpacity = cmp->opacity;

            // texture id
            task->addBindResource(GlBindingResource{0, renderPass->getTextureId(), GlShaderUniform::Texture});
            task->setParentSize(currentPass()->getViewport().w(), currentPass()->getViewport().h());
            currentPass()->addRenderTask(std::move(task));
        }
        delete(renderPass);
    }
}


/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

bool GlRenderer::clear()
{
    if (mRootTarget.invalid()) return false;

    mClearBuffer = true;
    return true;
}

Result GlRenderer::target(void* display, void* surface, void* context, int32_t id, uint32_t w, uint32_t h, ColorSpace cs)
{
    if (cs != ColorSpace::ABGR8888S) return Result::NonSupport;

    //assume the context zero is invalid
    if (!context || w == 0 || h == 0) return Result::InvalidArguments;

    mStateCache.invalidate();

    if (mContext) {
        currentContext();
        if (mContext != context) textures.clear();
    }

    flush();

    this->surface.stride = w;
    this->surface.w = w;
    this->surface.h = h;
    this->surface.cs = cs;

    mDisplay = display;
    mSurface = surface;
    mContext = context;
    mTargetFboId = static_cast<GLint>(id);

    auto ret = currentContext();
    // Cached values belong to the previous context. Numeric object ids can be
    // reused by the new context, so do not carry any binding assumptions over.
    mStateCache.invalidate();

    mRootTarget.viewport = {0, 0, int32_t(this->surface.w), int32_t(this->surface.h)};
    mRootTarget.init(mStateCache, this->surface.w, this->surface.h, mTargetFboId);
    mStateCache.invalidate();

    return ret ? Result::Success : Result::InsufficientCondition;
}


bool GlRenderer::sync()
{
    // State can also be touched while preparing textures and render targets.
    // Invalidate even for an empty sync() so the next render replays every
    // ThorVG-tracked assumption.
    mStateCache.invalidate();

#ifdef THORVG_ANALYTIC_AA_SUPPORT
    if (mContext) currentContext();
    coverageAtlas.flush(mStateCache);
#endif
    //nothing to be done.
    if (mRenderPassStack.empty()) {
#ifdef THORVG_ANALYTIC_AA_SUPPORT
        coverageAtlas.reclaim();
        mStateCache.invalidate();
#endif
        return true;
    }

    currentContext();

    // Keep this baseline limited to state ThorVG explicitly establishes.
    // Applications sharing the context must reset any other OpenGL state that
    // can affect rendering before calling sync().

    mStateCache.enable(GL_BLEND);
    mStateCache.enable(GL_SCISSOR_TEST);
    GL_CHECK(glCullFace(GL_FRONT_AND_BACK));
    GL_CHECK(glFrontFace(GL_CCW));
    mStateCache.enable(GL_DEPTH_TEST);
    mStateCache.depthFunc(GL_GREATER);

    auto task = mRenderPassStack.first()->endRenderPass<GlBlitTask>(mPrograms[GlPrograms::Blit], mTargetFboId);

    prepareBlitTask(task);

    task->clearBuffer = mClearBuffer;
    task->targetViewport = {0, 0, int32_t(surface.w), int32_t(surface.h)};

    if (mGpuBuffer.flushToGPU(mStateCache)) {
        mGpuBuffer.bind(mStateCache);
        task->run(mStateCache);
    }

    mGpuBuffer.unbind(mStateCache);

    mStateCache.disable(GL_SCISSOR_TEST);
    mStateCache.invalidate();

    clearDisposes();

    // Reset clear buffer flag to default (false) after use.    
    mClearBuffer = false; 

    delete task;

#ifdef THORVG_ANALYTIC_AA_SUPPORT
    coverageAtlas.reclaim();
#endif
    return true;
}


RenderRegion GlRenderer::region(RenderData data)
{
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    if (data) static_cast<GlDrawable*>(data)->done();
#endif
    return data ? static_cast<GlDrawable*>(data)->geometry.bounds() : RenderRegion{};
}


bool GlRenderer::preRender()
{
    if (mRootTarget.invalid()) return false;

    currentContext();
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    coverageAtlas.flush(mStateCache);
#endif
    if (!textures.flushPreprocess(mStateCache, mTargetFboId)) return false;
    mPrograms.init();
    mRenderPassStack.push(new GlRenderPass(&mRootTarget));

    return true;
}


bool GlRenderer::postRender()
{
    return true;
}


RenderCompositor* GlRenderer::target(const RenderRegion& region, TVG_UNUSED ColorSpace cs, TVG_UNUSED CompositionFlag flags)
{
    auto vp = region;
    if (currentPass()->isEmpty()) return nullptr;

    vp.intersect(currentPass()->getViewport());

    mComposeStack.push(new GlCompositor(vp, flags));
    return mComposeStack.last();
}


bool GlRenderer::beginComposite(RenderCompositor* cmp, MaskMethod method, uint8_t opacity)
{
    if (!cmp) return false;

    auto glCmp = static_cast<GlCompositor*>(cmp);
    glCmp->method = method;
    glCmp->opacity = opacity;
    glCmp->blendMethod = mBlendMethod;

    uint32_t index = mRenderPassStack.count - 1;
    if (index >= mComposePool.count) mComposePool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));

    if (glCmp->bbox.valid()) mRenderPassStack.push(new GlRenderPass(mComposePool[index]->getRenderTarget(glCmp->bbox)));
    else mRenderPassStack.push(new GlRenderPass(nullptr));

    return true;
}


bool GlRenderer::endComposite(RenderCompositor* cmp)
{
    if (mComposeStack.empty()) return false;
    if (mComposeStack.last() != cmp) return false;

    // end current render pass;
    auto curCmp = mComposeStack.pick();
    endRenderPass(curCmp);
    delete(curCmp);

    return true;
}


void GlRenderer::prepare(RenderEffect* effect, const Matrix& transform)
{
    // we must be sure, that we have intermediate FBOs
    if (mBlendPool.count < 1) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));
    if (mBlendPool.count < 2) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));

    mEffect.update(effect, transform);
}


bool GlRenderer::region(RenderEffect* effect)
{
    return mEffect.region(effect);
}


bool GlRenderer::render(TVG_UNUSED RenderCompositor* cmp, const RenderEffect* effect, TVG_UNUSED bool direct)
{
    return mEffect.render(const_cast<RenderEffect*>(effect), currentPass(), mBlendPool);
}


void GlRenderer::dispose(RenderEffect* effect)
{
    tvg::free(effect->rd);
    effect->rd = nullptr;
}


ColorSpace GlRenderer::colorSpace()
{
    return surface.cs;
}


const RenderSurface* GlRenderer::mainSurface()
{
    return &surface;
}


bool GlRenderer::blend(BlendMethod method)
{
    if (method == mBlendMethod) return true;

    mBlendMethod = (method == BlendMethod::Composition ? BlendMethod::Normal : method);

    return true;
}


bool GlRenderer::renderImage(void* data)
{
    auto image = static_cast<GlImage*>(data);
    if (!image) return false;

    if (currentPass()->isEmpty()) return true;

    auto vp = currentPass()->getViewport();
    auto bbox = image->geometry.viewport;
    bbox.intersect(vp);
    if (bbox.invalid()) return true;
    if (!image->geometry.drawable(RenderUpdateFlag::Image)) return true;
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    auto clipped = !image->clips.empty();
    Matrix inverseImage;
    if (clipped && (image->clipCoverage.status != CoverageStatus::Ready || !inverse(&image->geometry.matrix, &inverseImage))) return true;
#else
    if (skipClips(image->clips)) return true;  // TODO: move this in prepare() stage?
#endif

    auto drawDepth = currentPass()->nextDrawDepth();

    auto nativeBlending = nativeBlend(mBlendMethod);
    if (currentPass()->fbo == &mRootTarget && nativeBlending && image->clips.empty() && image->geometry.viewport == vp) {
        auto viewRegion = viewportRegion(vp, bbox);
        mSolidBatch.draw(*this, *image, drawDepth, viewRegion, viewRegion);
        return true;
    }

#ifndef THORVG_ANALYTIC_AA_SUPPORT
    if (!image->clips.empty()) drawClip(image->clips, bbox);
#endif
    bool complexBlend = beginComplexBlending(bbox, image->geometry.bounds());
    if (complexBlend) vp = currentPass()->getViewport();
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    auto task = new GlRenderTask(mPrograms[clipped ? GlPrograms::ClipImage : GlPrograms::Image], nativeBlending ? mBlendMethod : BlendMethod::Normal);
    if (clipped) {
        bindCoverage(task, image->clipCoverage);
        float matrix[GL_MAT3_STD140_SIZE];
        getMatrix3Std140(inverseImage, matrix);
        task->addBindResource(GlBindingResource{0, GlShaderUniformBlock::TransformInfo, mGpuBuffer.getBufferId(),
                                              mGpuBuffer.push(matrix, sizeof(matrix), true), sizeof(matrix)});
    } else image->geometry.draw(task, &mGpuBuffer, RenderUpdateFlag::Image);
#else
    auto task = new GlRenderTask(mPrograms[GlPrograms::Image], nativeBlending ? mBlendMethod : BlendMethod::Normal);
    image->geometry.draw(task, &mGpuBuffer, RenderUpdateFlag::Image);
#endif
    task->setDrawDepth(drawDepth);
    task->setViewMatrix(currentPass()->getViewMatrix());

    task->imageOpacity = image->opacity;

    // texture id
    task->addBindResource(GlBindingResource{0, image->texId, GlShaderUniform::Texture});

    auto taskBounds = bbox;
    taskBounds.intersect(vp);
    task->setViewport(viewportRegion(vp, taskBounds));

    currentPass()->addRenderTask(task);

    if (complexBlend) {
        auto task = new GlRenderTask(mPrograms[GlPrograms::Stencil]);
        image->geometry.draw(task, &mGpuBuffer, RenderUpdateFlag::Image);
        endBlendingCompose(task);
    }

    return true;
}


void GlRenderer::dispose(RenderData data)
{
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    doneCoverage();
#endif
    auto drawable = static_cast<GlDrawable*>(data);
    drawable->destroy(*this);
    delete (drawable);
}


RenderData GlRenderer::prepare(RenderSurface* surface, RenderData data, const Matrix& transform, const Array<RenderData>& clips, uint8_t opacity, FilterMethod filter, RenderUpdateFlag flags)
{
    auto image = static_cast<GlImage*>(data);
    if (!image) {
        image = new GlImage;
        flags = RenderUpdateFlag::All;
#ifdef THORVG_ANALYTIC_AA_SUPPORT
        coverageImages.back(image);
#endif
    }

    auto cacheStale = image->texId && (image->stamp != textures.stamp);
    if (cacheStale) flags |= RenderUpdateFlag::Image;
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    if (!clips.empty() && !image->clipCoverage.region.texture) flags |= RenderUpdateFlag::Clip;
#endif
    if (image->prepare(flags, {float(this->surface.w), float(this->surface.h)}, opacity, false)) return image;

    if (cacheStale || image->texId == 0 || image->surface != surface || image->filter != filter) {
        if (image->texId && image->stamp == textures.stamp)
            disposeTexture(textures.release(image->surface, image->filter, image->texId));
        image->texId = textures.retain(mStateCache, surface, filter);
        image->surface = surface;
        image->filter = filter;
        image->stamp = textures.stamp;
        image->geometry = GlGeometry();
    } else if (flags & RenderUpdateFlag::Image) {
        textures.upload(mStateCache, image->texId, surface, filter);
    }

    if (flags & (RenderUpdateFlag::Image | RenderUpdateFlag::Transform)) {
        image->geometry.transform(transform);
        image->geometry.tesselateImage(surface);
    }

    if (flags & RenderUpdateFlag::Clip) image->clips = clips;

    image->geometry.viewport = vport;
    image->opacity = opacity;

#ifdef THORVG_ANALYTIC_AA_SUPPORT
    image->clipCoverage.map.reset();
    image->clipCoverage.status = CoverageStatus::Empty;
    if (!image->clips.empty()) {
        for (auto& p : image->clips) static_cast<GlShape*>(p)->done();
        image->clipCoverage.map.bounds = image->geometry.bounds();
        image->clipCoverage.map.bounds.intersect(vport);
        image->clipCoverage.status = clipCoverage(image->clipCoverage.map, image->clips);
    }
    if (!stageCoverage(image->clipCoverage)) image->clipCoverage.status = CoverageStatus::Error;
#endif

    return image;
}


bool GlRenderer::preUpdate()
{
    if (mRootTarget.invalid()) return false;

    currentContext();
    return true;
}


bool GlRenderer::postUpdate()
{
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    // Join all readers before staging can change a shared clip's status.
    // The atlas borrows endpoint arrays until the flush below, before any further preparation.
    doneCoverage();
    INLIST_FOREACH(coverageShapes, shape) {
        if (shape->updateFill || !shape->fillCoverage.region.texture) {
            if (!stageCoverage(shape->fillCoverage)) shape->fillCoverage.status = CoverageStatus::Error;
        }
        if (shape->updateStroke || !shape->strokeCoverage.region.texture) {
            if (!stageCoverage(shape->strokeCoverage)) shape->strokeCoverage.status = CoverageStatus::Error;
        }
        shape->valid.fill = shape->fillCoverage.status == CoverageStatus::Ready;
        shape->valid.stroke = shape->strokeCoverage.status == CoverageStatus::Ready;
        shape->updateFill = shape->updateStroke = false;
    }
    coverageAtlas.flush(mStateCache);
#else
    for (auto shape : mPendingShapes) shape->done();
    mPendingShapes.clear();
#endif
    return true;
}


void GlRenderer::damage(TVG_UNUSED RenderData rd, TVG_UNUSED const RenderRegion& region)
{
    //TODO
}


bool GlRenderer::partial(TVG_UNUSED bool disable)
{
    //TODO
    return false;
}

uint32_t GlRenderer::dirtyRegions() const
{
    return 1;
}

Result GlRenderer::dirtyRegions(Region* regions, TVG_UNUSED uint32_t cnt) const
{
    *regions = {0, 0, int32_t(surface.w), int32_t(surface.h)};
    return Result::Success;
}


bool GlRenderer::intersectsImage(RenderData data, TVG_UNUSED const RenderRegion& region)
{
    if (!data) return false;
    auto image = static_cast<GlImage*>(data);
    if (image->opacity == 0) return false;
    const auto& bbox = image->geometry.bounds();
    if (region.intersected(bbox)) {
        if (image->clips.empty() && region.contained(bbox)) return true;
        GlIntersector intersector;
        if (intersector.intersect(image, RenderRegion::intersect(region, bbox))) return true;
    }
    return false;
}


bool GlRenderer::term()
{
    _rendererMtx.lock();

    if (_rendererCnt > 0) {
        _rendererMtx.unlock();
        return false;
    }

    glTerm();

    _rendererCnt = -1;
    _rendererMtx.unlock();

    return true;
}


GlRenderer* GlRenderer::gen(TVG_UNUSED uint32_t threads, TVG_UNUSED EngineOption op)
{
    //initialize engine
    _rendererMtx.lock();
    if (_rendererCnt == -1) {
        if (!glInit()) {
            TVGERR("GL_ENGINE", "Failed GL initialization!");
            _rendererMtx.unlock();
            return nullptr;
        }    
        _rendererCnt = 0;
    }
    ++_rendererCnt;
    _rendererMtx.unlock();

    return new GlRenderer;
}
