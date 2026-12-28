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

WgBatchTask::WgBatchTask(WgShape* first) :
    shapes{2}
{
    shapes.push(first);
}

void WgBatchTask::append(WgShape* shape, const GpuBatchScheduler::Slot& slot)
{
    shapes.push(shape);
    if (slot.batch.type == GpuBatch::Stencil) {
        // Each stencil shape contributes one cover quad.
        range.stroke = slot.batch.transform != nullptr;
        range.cover.vertexCount = slot.count * shape->bboxMesh.vbuffer.count;
        range.cover.indexCount = slot.count * shape->bboxMesh.ibuffer.count;
    }
    range.blend = slot.batch.blend;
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
    compositor.renderShapeBatch(context, shapes, range);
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
    blend = slot.batch.blend;
    viewport = slot.bounds.region;
}

void WgImageBatchTask::stage(WgCompositor& compositor)
{
    compositor.requestImages(images.data, images.count, range);
}

void WgImageBatchTask::run(WgContext& context, WgCompositor& compositor)
{
    compositor.drawImage(context, images[0], range, viewport, blend);
}

//***********************************************************************
// WgPaintTask
//***********************************************************************

void WgPaintTask::stage(WgCompositor& compositor)
{
    if (part == WgPaint::Image) {
        auto image = static_cast<WgImage*>(renderPaint);
        return compositor.requestImages(&image, 1, image->range);
    }
    auto shape = static_cast<WgShape*>(renderPaint);
    if (part == WgPaint::Fill) compositor.requestFill(shape, !shape->convex || blendMethod != BlendMethod::Normal);
    else if (part == WgPaint::Stroke) compositor.requestStroke(shape);
    else compositor.requestShape(shape);
}

void WgPaintTask::run(WgContext& context, WgCompositor& compositor)
{
    if (part == WgPaint::Image) return compositor.renderImage(context, static_cast<WgImage*>(renderPaint), blendMethod);
    auto shape = static_cast<WgShape*>(renderPaint);
    if (part == WgPaint::Fill) compositor.renderFill(context, shape, blendMethod);
    else if (part == WgPaint::Stroke) compositor.renderStroke(context, shape, blendMethod);
    else compositor.renderShape(context, shape, blendMethod);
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
    if (!shape->shape.setting.valid && !shape->stroke.setting.valid) return;
    if (!shape->clips.empty() || !gpuNativeBlend(blend)) {
        GpuBatch batch;
        batch.blend = blend;
        return add(shape, batch, scheduler, WgPaint::Shape);
    }

    auto addPart = [&](WgPaint::Part part) {
        auto stroke = part == WgPaint::Stroke;
        auto& paint = shape->paint(stroke);
        if (!paint.setting.valid || paint.mesh.ibuffer.empty()) return;

        GpuBatch batch;
        batch.blend = blend;
        batch.vertexCount = paint.mesh.vbuffer.count;
        batch.indexCount = paint.mesh.ibuffer.count;
        auto stencil = stroke ? (blend != BlendMethod::Normal || !shape->directStroke()) : !shape->convex;
        if (stencil) {
            batch.type = GpuBatch::Stencil;
            if (stroke) batch.transform = &shape->transform;
            else batch.mode = static_cast<uint8_t>(shape->fillRule);
            batch.vertexCount += shape->bboxMesh.vbuffer.count;
            batch.indexCount += shape->bboxMesh.ibuffer.count;
        } else if (!stroke && paint.setting.fillType == WgRenderSettingsType::Solid) {
            batch.type = GpuBatch::Solid;
        }
        add(shape, batch, scheduler, part);
    };
    if (shape->strokeFirst) addPart(WgPaint::Stroke);
    addPart(WgPaint::Fill);
    if (!shape->strokeFirst) addPart(WgPaint::Stroke);
}

void WgSceneTask::add(WgImage* image, BlendMethod blend, GpuBatchScheduler& scheduler)
{
    GpuBatch batch;
    batch.blend = blend;
    if (gpuNativeBlend(blend) && image->bindGroup) {
        batch.type = GpuBatch::Image;
        batch.resource = reinterpret_cast<uintptr_t>(image->bindGroup);
        batch.vertexCount = 4 * 2;  // One position and one UV per corner.
        batch.indexCount = 6;
    }
    add(image, batch, scheduler, WgPaint::Image);
}

void WgSceneTask::add(WgPaint* paint, GpuBatch& batch, GpuBatchScheduler& scheduler, WgPaint::Part part)
{
    const GpuBatchScheduler::Slot* slot = nullptr;
    if (paint->clips.empty()) {
        batch.viewport = paint->viewport;
        slot = scheduler.tryAppend(children.count, batch);
        if (!slot) {
            auto bounds = paint->clippedBounds(part);
            if (bounds.invalid()) return;
            slot = scheduler.schedule(children.count, batch, bounds);
        }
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
        else child = new WgBatchTask(static_cast<WgShape*>(first->renderPaint));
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
        case SceneEffect::GaussianBlur: compositor.gaussianBlur(context, targetState, (RenderEffectGaussianBlur*)effect, effectMesh); break;
        case SceneEffect::DropShadow: compositor.dropShadow(context, targetState, (RenderEffectDropShadow*)effect, effectMesh); break;
        case SceneEffect::Fill: compositor.fillEffect(context, targetState, (RenderEffectFill*)effect, effectMesh); break;
        case SceneEffect::Tint: compositor.tintEffect(context, targetState, (RenderEffectTint*)effect, effectMesh); break;
        case SceneEffect::Tritone: compositor.tritoneEffect(context, targetState, (RenderEffectTritone*)effect, effectMesh); break;
        case SceneEffect::MotionBlur: compositor.motionBlur(context, targetState, static_cast<const RenderEffectMotionBlur*>(effect), effectMesh); break;
        default: break;
    }
}
