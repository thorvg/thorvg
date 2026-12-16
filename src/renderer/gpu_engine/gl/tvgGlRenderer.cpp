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

#include "tvgFill.h"
#include "tvgGlCommon.h"
#include "tvgGlRenderer.h"
#include "tvgGlGpuBuffer.h"
#include "tvgGlRenderTask.h"
#include "tvgRender.h"

/************************************************************************/
/* Internal Class Implementation                                        */
/************************************************************************/

#define NOISE_LEVEL 0.5f

static int32_t _rendererCnt = -1;
static StrictKey _rendererMtx;

static constexpr float IDENTITY_VERTEX[] = {-1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f, -1.f};
static constexpr uint32_t RECT_INDEX[] = {0, 1, 2, 2, 1, 3};
static constexpr uint32_t RECT_INDEX_COUNT = sizeof(RECT_INDEX) / sizeof(RECT_INDEX[0]);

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
    if (texId && (stamp == renderer.textures.stamp))
        renderer.disposeTexture(renderer.textures.release(surface, filter, texId));
}

static bool _packGradientBlock(float* stopInfo, float* stopPoints, float* stopColors, const Fill::ColorStop* stops, uint32_t stopCnt, FillSpread spread, float alpha)
{
    stopInfo[1] = NOISE_LEVEL;
    stopInfo[2] = static_cast<int32_t>(spread);

    auto opaque = alpha == 1.0f;
    uint32_t nStops = 0;
    for (uint32_t i = 0; i < stopCnt; ++i) {
        if (nStops > 0 && stopPoints[nStops - 1] > stops[i].offset) {
            opaque = false;
            continue;
        }

        auto index = nStops++;
        stopPoints[index] = stops[i].offset;
        stopColors[index * 4 + 0] = stops[i].r / 255.f;
        stopColors[index * 4 + 1] = stops[i].g / 255.f;
        stopColors[index * 4 + 2] = stops[i].b / 255.f;
        stopColors[index * 4 + 3] = stops[i].a / 255.f * alpha;
        opaque &= stops[i].a == 255;
    }
    stopInfo[0] = nStops;
    return opaque;
}

static bool _skipRender(const Array<RenderData>& clips)
{
    if (clips.empty()) return false;

    // Clip geometries are prepared during update(), before this paint renders.
    // Clip masks are intersected, so one empty clip makes the paint invisible.
    for (auto& p : clips) {
        auto clip = static_cast<GlShape*>(p);
        auto flag = (clip->geometry.stroke.vertex.count > 0) ? RenderUpdateFlag::Stroke : RenderUpdateFlag::Path;
        if (!clip->geometry.drawable(flag)) return true;
    }

    return false;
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
    mScheduler.clear();
}


void GlRenderer::flush()
{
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

static RenderRegion _viewportRegion(const RenderRegion& vp, const RenderRegion& bbox)
{
    auto x = bbox.sx() - vp.sx();
    auto y = bbox.sy() - vp.sy();
    auto w = bbox.sw();
    auto h = bbox.sh();
    auto yGl = vp.sh() - y - h;

    return {x, yGl, x + w, yGl + h};
}

static bool _preparePrimitive(GlStencilCoverTask::Item& item, const GlGeometry& geometry, bool stroke, const RenderRegion& vp)
{
    // geometry.viewport carries the fast-tracked clip bounds; the pass
    // viewport can still be the full framebuffer.
    auto viewBounds = RenderRegion::intersect(geometry.viewport, vp);
    if (viewBounds.invalid()) return false;

    item.bbox = stroke ? geometry.strokeBBox : geometry.fillBBox;
    auto bbox = stroke ? gpuTransformBounds(item.bbox, geometry.matrix) : item.bbox;
    bbox.intersect(viewBounds);
    if (bbox.invalid()) return false;

    item.stencilBuffer = stroke ? &geometry.stroke : &geometry.fill;
    item.viewport = _viewportRegion(vp, bbox);
    item.viewBounds = _viewportRegion(vp, viewBounds);
    return true;
}

GlRenderTask* GlRenderer::createPrimitiveTask(GlPrograms::Type type, GlBlendSource source)
{
    if (gpuNativeBlend(mBlendMethod)) return new GlRenderTask(mPrograms[type], mBlendMethod);

    auto task = new GlRenderTask(mPrograms.blend(mBlendMethod, source), mBlendMethod);
    task->backdrop = currentPass()->getTextureId();
    return task;
}

void GlRenderer::drawPrimitive(GlShape& shape, const RenderColor& c, RenderUpdateFlag flag, int32_t depth)
{
    if (!shape.geometry.drawable(flag)) return;

    auto stroke = (flag & RenderUpdateFlag::Stroke) || (flag & RenderUpdateFlag::GradientStroke);
    GlStencilCoverTask::Item item(depth, mBlendMethod);
    if (!_preparePrimitive(item, shape.geometry, stroke, currentPass()->getViewport())) return;

    auto stencilMode = shape.geometry.stencilMode(flag);
    auto a = MULTIPLY(c.a, shape.opacity);
    if (!stroke && stencilMode == GlStencilMode::None && shape.clips.empty()) {
        currentPass()->addSolid(shape.geometry, {c.r, c.g, c.b, a}, mBlendMethod, depth, item.viewport, item.viewBounds);
        return;
    }

    if (flag & RenderUpdateFlag::Stroke) {
        auto strokeWidth = shape.geometry.strokeRenderWidth;
        if (strokeWidth < MIN_GL_STROKE_WIDTH) {
            auto alpha = strokeWidth / MIN_GL_STROKE_WIDTH;
            a = MULTIPLY(a, static_cast<uint8_t>(alpha * 255));
        }
    }
    item.color = {c.r, c.g, c.b, a};
    item.hasColor = true;

    // Repeated fragments can safely overwrite a result computed from the
    // same backdrop. Native blends need stencil coverage for overlapping strokes.
    auto native = gpuNativeBlend(mBlendMethod);
    if (stroke && (!native || (mBlendMethod == BlendMethod::Normal && a == 255))) {
        stencilMode = GlStencilMode::None;
    }

    if (stencilMode == GlStencilMode::None || !native) {
        item.cover = createPrimitiveTask(GlPrograms::Color, GlBlendSource::Solid);
        if (stencilMode == GlStencilMode::None) item.cover->setVertexColor(item.color);
    }

    currentPass()->addPrimitive(shape, flag, stencilMode, item);
}

void GlRenderer::drawPrimitive(GlShape& shape, const Fill* fill, RenderUpdateFlag flag, int32_t depth)
{
    if (!shape.geometry.drawable(flag)) return;

    auto stroke = (flag & RenderUpdateFlag::Stroke) || (flag & RenderUpdateFlag::GradientStroke);
    GlStencilCoverTask::Item item(depth, mBlendMethod);
    if (!_preparePrimitive(item, shape.geometry, stroke, currentPass()->getViewport())) return;

    const Fill::ColorStop* stops = nullptr;
    auto colorStopCnt = fill->colorStops(&stops);
    auto stopCnt = min(colorStopCnt, static_cast<uint32_t>(MAX_GRADIENT_STOPS));
    if (stopCnt < 1) return;

    auto type = fill->type();
    auto radial = type == Type::RadialGradient;
    auto conic = type == Type::ConicGradient;

    GlPrograms::Type taskType;
    auto blendSource = GlBlendSource::LinearGradient;

    float x, y, r, fx, fy, fr, angle;

    if (type == Type::LinearGradient) {
        taskType = GlPrograms::LinearGradient;
    } else if (radial) {
        auto radialFill = static_cast<const RadialGradient*>(fill);
        radialFill->radial(&x, &y, &r, &fx, &fy, &fr);
        // Uncorrectable radial gradients use the last stop as a solid color.
        if (!CONST_RADIAL(radialFill)->correct(fx, fy, fr)) {
            auto& stop = stops[colorStopCnt - 1];
            RenderColor color = {stop.r, stop.g, stop.b, stop.a};
            auto solidFlag = (flag & RenderUpdateFlag::GradientStroke) ? RenderUpdateFlag::Stroke : RenderUpdateFlag::Color;
            drawPrimitive(shape, color, solidFlag, depth);
            return;
        }

        taskType = GlPrograms::RadialGradient;
        blendSource = GlBlendSource::RadialGradient;
    } else if (conic) {
        static_cast<const ConicGradient*>(fill)->conic(&x, &y, &angle);
        taskType = GlPrograms::ConicGradient;
        blendSource = GlBlendSource::ConicGradient;
    } else return;

    auto task = createPrimitiveTask(taskType, blendSource);
    item.cover = task;

    float invMat3[GL_MAT3_STD140_SIZE];
    Matrix inv;
    inverse(&fill->transform(), &inv);
    if (!(flag & RenderUpdateFlag::GradientStroke)) {
        // World-space meshes need inverse model before gradient lookup. Local
        // gradient strokes already pass local positions to the shader.
        Matrix invShape;
        inverse(&shape.geometry.matrix, &invShape);
        inv = inv * invShape;
    }
    if (conic) inv = tvg::gpuConicTransform({x, y}, angle) * inv;
    getMatrix3Std140(inv, invMat3);

    auto alpha = shape.opacity / 255.f;

    if (flag & RenderUpdateFlag::GradientStroke) {
        auto strokeWidth = shape.geometry.strokeRenderWidth;
        if (strokeWidth < MIN_GL_STROKE_WIDTH) {
            alpha *= strokeWidth / MIN_GL_STROKE_WIDTH;
        }
    }

    uint32_t gradientOffset, gradientSize;
    bool opaque;

    if (type == Type::LinearGradient) {
        auto linearFill = static_cast<const LinearGradient*>(fill);

        GlLinearGradientBlock gradientBlock;
        opaque = _packGradientBlock(gradientBlock.nStops, gradientBlock.stopPoints, gradientBlock.stopColors, stops, stopCnt, fill->spread(), alpha);

        linearFill->linear(&gradientBlock.startPos[0], &gradientBlock.startPos[1], &gradientBlock.endPos[0], &gradientBlock.endPos[1]);
        memcpy(gradientBlock.invTransform, invMat3, sizeof(invMat3));

        gradientSize = sizeof(gradientBlock);
        gradientOffset = mGpuBuffer.push(&gradientBlock, gradientSize, true);
    } else if (radial) {
        GlRadialGradientBlock gradientBlock;
        opaque = _packGradientBlock(gradientBlock.nStops, gradientBlock.stopPoints, gradientBlock.stopColors, stops, stopCnt, fill->spread(), alpha);

        gradientBlock.centerPos[0] = fx;
        gradientBlock.centerPos[1] = fy;
        gradientBlock.centerPos[2] = x;
        gradientBlock.centerPos[3] = y;
        gradientBlock.radius[0] = fr;
        gradientBlock.radius[1] = r;
        memcpy(gradientBlock.invTransform, invMat3, sizeof(invMat3));

        gradientSize = sizeof(gradientBlock);
        gradientOffset = mGpuBuffer.push(&gradientBlock, gradientSize, true);
    } else {
        GlConicGradientBlock gradientBlock;
        opaque = _packGradientBlock(gradientBlock.nStops, gradientBlock.stopPoints, gradientBlock.stopColors, stops, stopCnt, FillSpread::Pad, alpha);
        memcpy(gradientBlock.invTransform, invMat3, sizeof(invMat3));

        gradientSize = sizeof(gradientBlock);
        gradientOffset = mGpuBuffer.push(&gradientBlock, gradientSize, true);
    }

    task->addBindResource(GlBindingResource{
        2,
        GlShaderUniformBlock::GradientInfo,
        mGpuBuffer.getBufferId(),
        gradientOffset,
        gradientSize,
    });

    auto stencilMode = shape.geometry.stencilMode(flag);
    if (stroke && (task->backdrop || (mBlendMethod == BlendMethod::Normal && opaque))) stencilMode = GlStencilMode::None;
    currentPass()->addPrimitive(shape, flag, stencilMode, item);
}


void GlRenderer::drawClip(Array<RenderData>& clips, const RenderRegion& viewBounds)
{
    if (viewBounds.invalid()) return;

    // Clip masks must stay inside the target paint view bounds. Fast-tracked
    // Lottie clips narrow geometry.viewport while the pass viewport remains
    // full-size; using the pass viewport here can affect neighboring animations.
    auto identityVertexOffset = mGpuBuffer.push(IDENTITY_VERTEX, sizeof(IDENTITY_VERTEX));
    auto identityIndexOffset = mGpuBuffer.pushIndex(RECT_INDEX, sizeof(RECT_INDEX));

    auto pass = currentPass();
    Array<int32_t> clipDepths(clips.count);
    clipDepths.count = clips.count;

    for (int32_t i = clips.count - 1; i >= 0; i--) {
        clipDepths[i] = pass->nextDrawDepth();
    }

    const auto& passViewport = pass->getViewport();
    const auto viewRegion = _viewportRegion(passViewport, viewBounds);

    for (uint32_t i = 0; i < clips.count; ++i) {
        auto shape = static_cast<GlShape*>(clips[i]);
        auto flag = (shape->geometry.stroke.vertex.count > 0) ? RenderUpdateFlag::Stroke : RenderUpdateFlag::Path;

        auto clipTask = new GlRenderTask(mPrograms[GlPrograms::Stencil]);
        clipTask->setDrawDepth(clipDepths[i]);
        clipTask->setViewMatrix(pass->getViewMatrix(shape->geometry, flag));
        shape->geometry.draw(clipTask, &mGpuBuffer, flag);

        auto clipBounds = shape->geometry.bounds();
        clipBounds.intersect(viewBounds);
        clipTask->setViewport(_viewportRegion(passViewport, clipBounds));

        auto maskTask = new GlRenderTask(mPrograms[GlPrograms::Stencil]);

        maskTask->setDrawDepth(clipDepths[i]);
        maskTask->addVertexLayout(GlVertexLayout{0, 2, 2 * sizeof(float), identityVertexOffset, GL_FLOAT, GL_FALSE, mGpuBuffer.getBufferId()});
        maskTask->setDrawRange(identityIndexOffset, RECT_INDEX_COUNT);
        maskTask->setViewport(viewRegion);

        pass->addRenderTask(new GlClipTask(clipTask, maskTask));
    }
}


GlRenderPass* GlRenderer::currentPass()
{
    if (mRenderPassStack.empty()) return nullptr;
    return mRenderPassStack.last();
}

void GlRenderer::blendImage(GlRenderTask* image, const RenderRegion& bounds)
{
    if (mBlendPool.empty()) mBlendPool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));

    GlRenderPass source(mBlendPool[0]->getRenderTarget(bounds), mPrograms, mGpuBuffer, mScheduler);
    image->setViewMatrix(source.getViewMatrix());
    image->setDrawDepth(source.nextDrawDepth());
    image->viewport = {0, 0, bounds.sw(), bounds.sh()};
    source.addRenderTask(image);

    // The stencil uses the same positions and indices in the parent view.
    auto pass = currentPass();
    auto stencil = new GlRenderTask(mPrograms[GlPrograms::Stencil]);
    stencil->addVertexLayout(image->vertexLayout.first());
    stencil->setDrawRange(image->indexOffset, image->indexCnt);
    stencil->setViewMatrix(pass->getViewMatrix());
    stencil->setDrawDepth(pass->nextDrawDepth());
    stencil->viewport = _viewportRegion(pass->getViewport(), bounds);

    auto program = mPrograms.blend(mBlendMethod, GlBlendSource::Image);
    auto task = source.endRenderPass<GlComplexBlendTask>(program, pass->getFboId());
    task->stencilTask = stencil;
    task->blendMethod = mBlendMethod;
    task->backdrop = pass->getTextureId();
    task->setParentSize(pass->getViewport().w(), pass->getViewport().h());
    prepareCmpTask(task, bounds, source.getFboWidth(), source.getFboHeight());
    task->setDrawDepth(pass->nextDrawDepth());
    task->addBindResource({0, source.getTextureId(), GlShaderUniform::SourceTexture});
    pass->addRenderTask(task);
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
    uint32_t indexOffset = mGpuBuffer.pushIndex(RECT_INDEX, sizeof(RECT_INDEX));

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
    } else {
        auto renderPass = mRenderPassStack.pick();
        if (!renderPass->isEmpty()) {
            auto native = gpuNativeBlend(glCmp->blendMethod);
            auto program = native ? mPrograms[GlPrograms::Image] : mPrograms.blend(glCmp->blendMethod, GlBlendSource::Scene);
            auto task = renderPass->endRenderPass<GlDrawBlitTask>(program, currentPass()->getFboId());
            task->blendMethod = glCmp->blendMethod;
            task->setRenderSize(glCmp->bbox.w(), glCmp->bbox.h());
            prepareCmpTask(task, glCmp->bbox, renderPass->getFboWidth(), renderPass->getFboHeight());
            task->setDrawDepth(currentPass()->nextDrawDepth());

            if (native) {
                task->bindImage(renderPass->getTextureId(), cmp->opacity);
            } else {
                task->backdrop = currentPass()->getTextureId();
                uint32_t info[4] = {cmp->opacity, 0, 0, 0};
                task->addBindResource({0, GlShaderUniformBlock::ColorInfo, mGpuBuffer.getBufferId(), mGpuBuffer.push(info, sizeof(info), true), sizeof(info)});
                task->addBindResource({0, renderPass->getTextureId(), GlShaderUniform::SourceTexture});
            }
            task->setParentSize(currentPass()->getViewport().w(), currentPass()->getViewport().h());
            currentPass()->addRenderTask(task);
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

    //nothing to be done.
    if (mRenderPassStack.empty()) return true;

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

    return true;
}


bool GlRenderer::bounds(RenderData data, Point* pt4, const Matrix& m)
{
    if (!data) return false;

    auto shape = static_cast<GlShape*>(data);
    if (!shape->valid.stroke) return false;

    tvg::BBox bbox;
    bbox.init();
    for (auto vert : shape->geometry.stroke.vertex) {
        vert *= m;
        bbox = {min(bbox.min, vert), max(bbox.max, vert)};
    }

    pt4[0] = bbox.min;
    pt4[1] = {bbox.max.x, bbox.min.y};
    pt4[2] = bbox.max;
    pt4[3] = {bbox.min.x, bbox.max.y};
    return true;
}


RenderRegion GlRenderer::region(RenderData data)
{
    return data ? static_cast<GlDrawable*>(data)->geometry.bounds() : RenderRegion{};
}


bool GlRenderer::preRender()
{
    if (mRootTarget.invalid()) return false;

    currentContext();
    if (!textures.flushPreprocess(mStateCache, mTargetFboId)) return false;
    mPrograms.init();
    mRenderPassStack.push(new GlRenderPass(&mRootTarget, mPrograms, mGpuBuffer, mScheduler));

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

    mScheduler.reset();
    uint32_t index = mRenderPassStack.count - 1;
    if (index >= mComposePool.count) mComposePool.push(new GlRenderTargetPool(surface.w, surface.h, mStateCache));

    auto target = glCmp->bbox.valid() ? mComposePool[index]->getRenderTarget(glCmp->bbox) : nullptr;
    mRenderPassStack.push(new GlRenderPass(target, mPrograms, mGpuBuffer, mScheduler));

    return true;
}


bool GlRenderer::endComposite(RenderCompositor* cmp)
{
    if (mComposeStack.empty()) return false;
    if (mComposeStack.last() != cmp) return false;

    // end current render pass;
    mScheduler.reset();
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

    auto pass = currentPass();
    if (pass->isEmpty() || !image->geometry.drawable(RenderUpdateFlag::Image)) return true;

    auto& vp = pass->getViewport();
    auto view = RenderRegion::intersect(image->geometry.viewport, vp);
    if (view.invalid() || _skipRender(image->clips)) return true;

    // Reserve the draw depth before clips write their depth masks.
    auto depth = pass->nextDrawDepth();
    if (!image->clips.empty()) drawClip(image->clips, view);

    auto bounds = RenderRegion::intersect(image->geometry.bounds(), view);
    if (bounds.invalid()) return true;

    auto native = gpuNativeBlend(mBlendMethod);
    if (pass->fbo == &mRootTarget && native && image->clips.empty() && image->geometry.viewport == vp) {
        pass->addImage(*image, mBlendMethod, depth, _viewportRegion(vp, bounds));
        return true;
    }

    auto task = new GlRenderTask(mPrograms[GlPrograms::Image], native ? mBlendMethod : BlendMethod::Normal);
    image->geometry.draw(task, &mGpuBuffer, RenderUpdateFlag::Image);
    task->bindImage(image->texId, static_cast<uint8_t>(image->opacity));
    if (native) {
        task->setViewMatrix(pass->getViewMatrix());
        task->setDrawDepth(depth);
        task->viewport = _viewportRegion(vp, view);
        pass->addRenderTask(task);
    } else blendImage(task, bounds);

    return true;
}


bool GlRenderer::renderShape(RenderData data)
{
    auto shape = static_cast<GlShape*>(data);
    if (currentPass()->isEmpty() || (!shape->valid.fill && !shape->valid.stroke)) return true;

    auto bbox = shape->geometry.viewport;
    bbox.intersect(currentPass()->getViewport());
    if (bbox.invalid()) return true;
    if (_skipRender(shape->clips)) return true;  // TODO: move this in prepare() stage?

    int32_t drawDepth1 = 0, drawDepth2 = 0;
    if (shape->valid.fill) drawDepth1 = currentPass()->nextDrawDepth();
    if (shape->valid.stroke) drawDepth2 = currentPass()->nextDrawDepth();

    if (!shape->clips.empty()) drawClip(shape->clips, bbox);

    auto processFill = [&]() {
        if (shape->valid.fill) {
            if (const auto& gradient = shape->rshape->fill) {
                drawPrimitive(*shape, gradient, RenderUpdateFlag::Gradient, drawDepth1);
            } else if (shape->rshape->color.a > 0) {
                drawPrimitive(*shape, shape->rshape->color, RenderUpdateFlag::Color, drawDepth1);
            }
        }
    };

    auto processStroke = [&]() {
        if (shape->valid.stroke) {
            if (const auto& gradient = shape->rshape->strokeFill()) {
                drawPrimitive(*shape, gradient, RenderUpdateFlag::GradientStroke, drawDepth2);
            } else if (shape->rshape->strk->color.a > 0) {
                drawPrimitive(*shape, shape->rshape->strk->color, RenderUpdateFlag::Stroke, drawDepth2);
            }
        }
    };

    if (shape->rshape->strokeFirst()) {
        processStroke();
        processFill();
    } else {
        processFill();
        processStroke();
    }

    return true;
}


void GlRenderer::dispose(RenderData data)
{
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
    }

    auto cacheStale = image->texId && (image->stamp != textures.stamp);
    if (cacheStale) flags |= RenderUpdateFlag::Image;
    if (image->prepare(flags, {float(this->surface.w), float(this->surface.h)}, opacity, false)) return image;

    if (cacheStale || image->texId == 0 || image->surface != surface || image->filter != filter) {
        image->destroy(*this);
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

    return image;
}

RenderData GlRenderer::prepare(const RenderShape& rshape, RenderData data, const Matrix& transform, const Array<RenderData>& clips, uint8_t opacity, RenderUpdateFlag flags, bool clipper)
{
    auto shape = static_cast<GlShape*>(data);
    if (shape) {
        shape->done();
    } else {
        shape = new GlShape;
        shape->rshape = &rshape;
        flags = RenderUpdateFlag::All;
    }

    if (shape->GlDrawable::prepare(flags, {float(surface.w), float(surface.h)}, opacity, clipper)) return shape;

    if (flags & RenderUpdateFlag::Path) shape->geometry = GlGeometry();

    shape->geometry.transform(transform);
    shape->geometry.viewport = vport;
    shape->opacity = opacity;
    if (flags & RenderUpdateFlag::Clip) shape->clips = clips;

    // TODO: rebuild thin fills and their opacity multiplier when stroke width changes from nonzero to zero?
    if (flags & (RenderUpdateFlag::Path | RenderUpdateFlag::Transform | RenderUpdateFlag::Stroke)) {
        shape->geometryFlags = flags;
        if (gpuSmallShape(rshape)) shape->run(0);
        else {
            mPendingShapes.push(shape);
            TaskScheduler::request(shape);
        }
    } else {
        shape->opacity *= shape->multiplier;
    }

    return shape;
}


bool GlRenderer::preUpdate()
{
    if (mRootTarget.invalid()) return false;

    currentContext();
    return true;
}


bool GlRenderer::postUpdate()
{
    for (auto shape : mPendingShapes) shape->done();
    mPendingShapes.clear();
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

bool GlRenderer::intersectsShape(RenderData data, TVG_UNUSED const RenderRegion& region)
{
    if (!data) return false;
    auto shape = (GlShape*)data;
    if (shape->opacity == 0) return false;
    const auto& bbox = shape->geometry.bounds();
    if (region.intersected(bbox)) {
        if (region.contained(bbox)) return true;
        GlIntersector intersector;
        return intersector.intersect(shape, RenderRegion::intersect(region, bbox));
    }
    return false;
}


bool GlRenderer::intersectsImage(RenderData data, TVG_UNUSED const RenderRegion& region)
{
    if (!data) return false;
    auto image = static_cast<GlImage*>(data);
    if (image->opacity == 0) return false;
    const auto& bbox = image->geometry.bounds();
    if (region.intersected(bbox)) {
        if (region.contained(bbox)) return true;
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
