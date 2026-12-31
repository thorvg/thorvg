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

#include "tvgWgRenderTask.h"
#include <iostream>

//***********************************************************************
// WgBatchTask
//***********************************************************************

WgBatchTask::WgBatchTask(WgShape* first, WgShape* second, bool stencilBatch) :
    shapes{2}, stencilBatch(stencilBatch)
{
    shapes.push(first);
    shapes.push(second);
}

void WgBatchTask::stage(WgCompositor& compositor)
{
    if (stencilBatch) compositor.requestStencilBatch(shapes, stencilRange);
    else compositor.requestSolidBatch(shapes, solidRange);
}

void WgBatchTask::run(WgContext&, WgCompositor& compositor)
{
    if (stencilBatch) compositor.renderStencilBatch(shapes, stencilRange);
    else compositor.renderSolidBatch(solidRange);
}

//***********************************************************************
// WgImageBatchTask
//***********************************************************************

WgImageBatchTask::WgImageBatchTask(WgImage* first, WgImage* second) : images{2}
{
    images.push(first);
    images.push(second);
}

void WgImageBatchTask::stage(WgCompositor& compositor)
{
    compositor.requestImageBatch(images, range);
}

void WgImageBatchTask::run(WgContext&, WgCompositor& compositor)
{
    compositor.renderImageBatch(images[0], range);
}

//***********************************************************************
// WgPaintTask
//***********************************************************************

void WgPaintTask::stage(WgCompositor& compositor)
{
    if (renderPaint->type() == tvg::Type::Shape) compositor.requestShape((WgShape*)renderPaint);
    if (renderPaint->type() == tvg::Type::Picture) compositor.requestImage((WgImage*)renderPaint);
}

void WgPaintTask::run(WgContext& context, WgCompositor& compositor)
{
    if (renderPaint->type() == tvg::Type::Shape) compositor.renderShape(context, (WgShape*)renderPaint, blendMethod);
    if (renderPaint->type() == tvg::Type::Picture) compositor.renderImage(context, (WgImage*)renderPaint, blendMethod);
}

//***********************************************************************
// WgSceneTask
//***********************************************************************

void WgSceneTask::stage(WgCompositor& compositor)
{
    if (targetState.bounds.invalid()) return;
    // Feather generates its full-screen triangle from the vertex index.
    auto needsQuad = effects.count > 1 || (!effects.empty() && effects[0]->type != SceneEffect::Feather);
    compositor.requestScene(targetState, composeMesh, effectMesh, dstScene ? &dstScene->targetState : nullptr, maskScene ? &maskScene->targetState : nullptr, needsQuad);
    // stage all resources used by the scene tree
    for (auto& task : children) {
        task->stage(compositor);
    }
}

// run all, including all shapes drawing, blending, composition and effect
void WgSceneTask::run(WgContext& context, WgCompositor& compositor)
{
    if (targetState.bounds.invalid()) return;
    // Preserve the canvas contents when clearing is disabled; temporary scenes always clear.
    compositor.beginRenderPassMS(context, targetState, clearBuffer);
    runChildren(context, compositor);  // run all children (scenes and shapes)
    compositor.endRenderPass();

    // apply effect for current scene
    for (auto& effect : effects) {
        runEffect(context, compositor, effect);
    }

    if (!dstScene) return;  // there's no point in continuing (e.g., the root scene)

    // scene blending
    if (compose->method == MaskMethod::None) {
        compositor.beginRenderPassMS(context, dstScene->targetState, false);
        compositor.renderScene(context, targetState.target, compose, composeMesh);
        // scene composition (for scenes, that have a handle to mask)
    } else if (maskScene) {
        compositor.beginRenderPassMS(context, dstScene->targetState, false);
        compositor.composeScene(context, targetState.target, maskScene->targetState.target, compose, composeMesh);
    }
}


void WgSceneTask::runChildren(WgContext& context, WgCompositor& compositor)
{
    for (auto renderTask : children) {
        // we need to restore current render pass without clear
        compositor.beginRenderPassMS(context, targetState, false);
        // run children (shape or scene)
        renderTask->run(context, compositor);
    }
}

void WgSceneTask::runEffect(WgContext& context, WgCompositor& compositor, const RenderEffect* effect)
{
    switch (effect->type) {
        case SceneEffect::Feather: compositor.feather(context, targetState, static_cast<const RenderEffectFeather*>(effect)); break;
        case SceneEffect::GaussianBlur: compositor.gaussianBlur(context, targetState, (RenderEffectGaussianBlur*)effect, effectMesh); break;
        case SceneEffect::DropShadow: compositor.dropShadow(context, targetState, (RenderEffectDropShadow*)effect, effectMesh); break;
        case SceneEffect::Fill: compositor.fillEffect(context, targetState, (RenderEffectFill*)effect, effectMesh); break;
        case SceneEffect::Tint: compositor.tintEffect(context, targetState, (RenderEffectTint*)effect, effectMesh); break;
        case SceneEffect::Tritone: compositor.tritoneEffect(context, targetState, (RenderEffectTritone*)effect, effectMesh); break;
        case SceneEffect::MotionBlur: compositor.motionBlur(context, targetState, static_cast<const RenderEffectMotionBlur*>(effect), effectMesh); break;
        default: break;
    }
}
