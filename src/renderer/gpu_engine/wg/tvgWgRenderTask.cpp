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

//***********************************************************************
// WgBatchTask
//***********************************************************************

WgBatchTask::WgBatchTask(WgShape* first, BlendMethod blendMethod) :
    shapes{2}, blendMethod(blendMethod)
{
    shapes.push(first);
}

void WgBatchTask::append(WgShape* shape, const GpuBatchScheduler::Slot& slot)
{
    shapes.push(shape);
    if (slot.batch.type == GpuBatch::Stencil) {
        // Each stencil shape contributes one cover quad.
        range.cover.vertexCount = slot.count * shape->bboxMesh.vbuffer.count;
        range.cover.indexCount = slot.count * shape->bboxMesh.ibuffer.count;
    }
    range.viewport = slot.bounds.region;
    range.vertexCount = slot.batch.vertexCount - range.cover.vertexCount;
    range.indexCount = slot.batch.indexCount - range.cover.indexCount;
}

void WgBatchTask::stage(WgCompositor& compositor)
{
    compositor.requestShapeBatch(shapes, range);
}

void WgBatchTask::run(WgContext& context, WgCompositor& compositor)
{
    if (range.cover.indexCount) compositor.renderStencilBatch(shapes, range);
    else compositor.renderSolidBatch(context, range, blendMethod);
}

//***********************************************************************
// WgImageBatchTask
//***********************************************************************

WgImageBatchTask::WgImageBatchTask(WgImage* first) :
    images{2}
{
    images.push(first);
}

void WgImageBatchTask::append(WgImage* image, const GpuBatchScheduler::Slot& slot)
{
    images.push(image);
    range.viewport = slot.bounds.region;
    range.vertexCount = slot.batch.vertexCount / 2;  // position and UV
    range.indexCount = slot.batch.indexCount;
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
    if (renderPaint->type() == tvg::Type::Shape) {
        auto shape = static_cast<WgShape*>(renderPaint);
        if (part == Fill) compositor.requestFill(shape);
        else if (part == Stroke) compositor.requestStroke(shape);
        else compositor.requestShape(shape);
    } else if (renderPaint->type() == tvg::Type::Picture) compositor.requestImage(static_cast<WgImage*>(renderPaint));
}

void WgPaintTask::run(WgContext& context, WgCompositor& compositor)
{
    if (renderPaint->type() == tvg::Type::Shape) {
        auto shape = static_cast<WgShape*>(renderPaint);
        if (part == Fill) compositor.renderFill(context, shape, blendMethod);
        else if (part == Stroke) compositor.renderStroke(context, shape, blendMethod);
        else compositor.renderShape(context, shape, blendMethod);
    } else if (renderPaint->type() == tvg::Type::Picture) compositor.renderImage(context, static_cast<WgImage*>(renderPaint), blendMethod);
}

//***********************************************************************
// WgSceneTask
//***********************************************************************

WgSceneTask::~WgSceneTask()
{
    for (auto child : children)
        delete child;
}

void WgSceneTask::add(WgShape* shape, BlendMethod blend, GpuBatchScheduler& scheduler)
{
    auto& fill = shape->shape;
    auto& stroke = shape->stroke;
    if (!fill.setting.valid && !stroke.setting.valid) return;
    auto hasStroke = stroke.setting.valid && !stroke.mesh.ibuffer.empty();

    GpuBatch batch;
    batch.blend = blend;
    if (fill.setting.valid && !fill.mesh.ibuffer.empty() && (!hasStroke || blend == BlendMethod::Normal)) {
        if (shape->convex && fill.setting.fillType == WgRenderSettingsType::Solid) {
            batch.type = GpuBatch::Solid;
            batch.vertexCount = fill.mesh.vbuffer.count;
            batch.indexCount = fill.mesh.ibuffer.count;
        } else if (!shape->convex && !hasStroke && blend == BlendMethod::Normal) {
            batch.type = GpuBatch::Stencil;
            batch.mode = static_cast<uint8_t>(shape->fillRule);
            batch.vertexCount = fill.mesh.vbuffer.count + shape->bboxMesh.vbuffer.count;
            batch.indexCount = fill.mesh.ibuffer.count + shape->bboxMesh.ibuffer.count;
        }
    }

    if (batch.type != GpuBatch::Solid || !hasStroke || !shape->clips.empty()) return add(shape, batch, scheduler);

    // Only the fill can join a batch. Keep the stroke in paint order.
    GpuBatch outline;
    if (shape->strokeFirst) add(shape, outline, scheduler, WgPaintTask::Stroke);
    add(shape, batch, scheduler, WgPaintTask::Fill);
    if (!shape->strokeFirst) add(shape, outline, scheduler, WgPaintTask::Stroke);
}

void WgSceneTask::add(WgImage* image, BlendMethod blend, GpuBatchScheduler& scheduler)
{
    GpuBatch batch;
    batch.blend = blend;
    if (blend == BlendMethod::Normal && image->bindGroup) {
        batch.type = GpuBatch::Image;
        batch.resource = reinterpret_cast<uintptr_t>(image->bindGroup);
        batch.opacity = image->opacity;
        batch.vertexCount = image->mesh.vbuffer.count + image->mesh.tbuffer.count;
        batch.indexCount = image->mesh.ibuffer.count;
    }
    add(image, batch, scheduler);
}

void WgSceneTask::add(WgPaint* paint, GpuBatch& batch, GpuBatchScheduler& scheduler, WgPaintTask::Part part)
{
    const GpuBatchScheduler::Slot* slot = nullptr;
    if (paint->clips.empty()) {
        auto bounds = paint->clippedBounds();
        if (bounds.invalid()) return;
        batch.viewport = paint->viewport;
        slot = scheduler.schedule(children.count, batch, bounds);
    }
    if (!slot) {
        children.push(new WgPaintTask(paint, batch.blend, part));
        return;
    }

    // Promote the first paint only when a second draw joins it.
    auto& child = children[slot->index];
    if (slot->count == 2) {
        auto first = static_cast<WgPaintTask*>(child);
        if (batch.type == GpuBatch::Image) child = new WgImageBatchTask(static_cast<WgImage*>(first->renderPaint));
        else child = new WgBatchTask(static_cast<WgShape*>(first->renderPaint), batch.blend);
        delete first;
    }

    if (batch.type == GpuBatch::Image) static_cast<WgImageBatchTask*>(child)->append(static_cast<WgImage*>(paint), *slot);
    else static_cast<WgBatchTask*>(child)->append(static_cast<WgShape*>(paint), *slot);
}

void WgSceneTask::stage(WgCompositor& compositor)
{
    if (targetState.bounds.invalid()) return;
    compositor.requestScene(targetState, composeMesh, effectMesh, dstScene ? &dstScene->targetState : nullptr, maskScene ? &maskScene->targetState : nullptr, !effects.empty());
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
        compositor.beginRenderPassMS(context, dstScene->targetState, false, !gpuNativeBlend(compose->blend));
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
        case SceneEffect::GaussianBlur: compositor.gaussianBlur(context, targetState, (RenderEffectGaussianBlur*)effect, effectMesh); break;
        case SceneEffect::DropShadow: compositor.dropShadow(context, targetState, (RenderEffectDropShadow*)effect, effectMesh); break;
        case SceneEffect::Fill: compositor.fillEffect(context, targetState, (RenderEffectFill*)effect, effectMesh); break;
        case SceneEffect::Tint: compositor.tintEffect(context, targetState, (RenderEffectTint*)effect, effectMesh); break;
        case SceneEffect::Tritone: compositor.tritoneEffect(context, targetState, (RenderEffectTritone*)effect, effectMesh); break;
        case SceneEffect::MotionBlur: compositor.motionBlur(context, targetState, static_cast<const RenderEffectMotionBlur*>(effect), effectMesh); break;
        default: break;
    }
}
