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

#include <cmath>
#include "tvgWgSolidBatch.h"

static void _replaceTask(Array<WgRenderTask*>& list, WgRenderTask* oldTask, WgRenderTask* newTask)
{
    for (int32_t i = static_cast<int32_t>(list.count) - 1; i >= 0; --i) {
        if (list[i] == oldTask) {
            list[i] = newTask;
            return;
        }
    }
}

bool WgSolidBatch::clipBounds(const BBox& bbox, const RenderRegion& viewport, RenderRegion& bounds)
{
    if (viewport.invalid()) return false;
    if (!std::isfinite(bbox.min.x) || !std::isfinite(bbox.min.y) || !std::isfinite(bbox.max.x) || !std::isfinite(bbox.max.y)) return false;

    const auto minX = tvg::clamp(static_cast<double>(bbox.min.x), static_cast<double>(viewport.xMin), static_cast<double>(viewport.xMax));
    const auto minY = tvg::clamp(static_cast<double>(bbox.min.y), static_cast<double>(viewport.yMin), static_cast<double>(viewport.yMax));
    const auto maxX = tvg::clamp(static_cast<double>(bbox.max.x), static_cast<double>(viewport.xMin), static_cast<double>(viewport.xMax));
    const auto maxY = tvg::clamp(static_cast<double>(bbox.max.y), static_cast<double>(viewport.yMin), static_cast<double>(viewport.yMax));
    if (maxX <= minX || maxY <= minY) return false;

    bounds = {static_cast<int32_t>(std::floor(minX)), static_cast<int32_t>(std::floor(minY)), static_cast<int32_t>(std::ceil(maxX)), static_cast<int32_t>(std::ceil(maxY))};
    return true;
}

bool WgSolidBatch::imageBounds(const WgImage* rdata, RenderRegion& bounds)
{
    if (rdata->mesh.vbuffer.empty()) return false;

    BBox bbox = {rdata->mesh.vbuffer[0], rdata->mesh.vbuffer[0]};
    for (uint32_t i = 1; i < rdata->mesh.vbuffer.count; ++i) {
        bbox.min = tvg::min(bbox.min, rdata->mesh.vbuffer[i]);
        bbox.max = tvg::max(bbox.max, rdata->mesh.vbuffer[i]);
    }
    return clipBounds(bbox, rdata->viewport, bounds);
}

void WgSolidBatch::drawShapeBatch(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgShape* rdata, const GpuBatchRequest& req, bool stencilBatch, Array<WgRenderTask*>& renderTaskList)
{
    auto match = scheduler.schedule(sceneTask, reinterpret_cast<void* const*>(sceneTask->children.data), sceneTask->children.count, req);
    if (!match.matched) {
        auto task = new WgPaintTask(rdata, BlendMethod::Normal);
        sceneTask->children.push(task);
        renderTaskList.push(task);
        scheduler.bindTask(match, task);
        return;
    }

    if (match.promoted) {
        auto oldTask = static_cast<WgPaintTask*>(match.task);
        auto batchTask = new WgBatchTask(static_cast<WgShape*>(oldTask->renderPaint), rdata, stencilBatch);
        sceneTask->children[match.taskIndex] = batchTask;
        _replaceTask(renderTaskList, oldTask, batchTask);
        delete oldTask;
        scheduler.bindTask(match, batchTask);
    } else {
        static_cast<WgBatchTask*>(match.task)->shapes.push(rdata);
    }
}

static inline bool eligible(const WgShape* rdata, BlendMethod blendMethod, RenderRegion& bounds)
{
    if (blendMethod != BlendMethod::Normal) return false;
    if (!rdata->shape.setting.valid || rdata->shape.setting.fillType != WgRenderSettingsType::Solid) return false;
    if (!rdata->convex || rdata->viewport.invalid() || !rdata->clips.empty()) return false;
    if (rdata->shape.mesh.vbuffer.empty() || rdata->shape.mesh.ibuffer.empty()) return false;
    if (rdata->stroke.setting.valid && !rdata->stroke.mesh.ibuffer.empty()) return false;
    return WgSolidBatch::clipBounds(rdata->bbox, rdata->viewport, bounds);
}

static inline bool eligible(const WgImage* rdata, BlendMethod blendMethod, RenderRegion& bounds)
{
    if (blendMethod != BlendMethod::Normal) return false;
    if (rdata->viewport.invalid() || !rdata->clips.empty() || !rdata->bindGroup || !rdata->surface) return false;
    if (rdata->mesh.vbuffer.empty() || rdata->mesh.ibuffer.empty()) return false;
    return WgSolidBatch::imageBounds(rdata, bounds);
}

bool WgSolidBatch::draw(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgShape* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList)
{
    RenderRegion bounds;
    if (!eligible(rdata, blendMethod, bounds)) return false;

    GpuBatchRequest req = {
        {rdata->viewport, 0, GpuBatchKind::Solid, blendMethod, 0, 255},
        bounds,
        rdata->shape.mesh.vbuffer.count,
        rdata->shape.mesh.ibuffer.count,
        false,
        rdata->viewport.sh() > rdata->viewport.sw(),
    };
    drawShapeBatch(scheduler, sceneTask, rdata, req, false, renderTaskList);
    return true;
}

bool WgSolidBatch::draw(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgImage* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList)
{
    RenderRegion bounds;
    if (!eligible(rdata, blendMethod, bounds)) return false;

    auto opacity = static_cast<uint8_t>(std::lround(rdata->setting.settings.options.vec[3] * 255.0f));
    GpuBatchRequest req = {
        {rdata->viewport, reinterpret_cast<uintptr_t>(rdata->bindGroup), GpuBatchKind::Image, blendMethod, static_cast<uint8_t>(rdata->surface->cs), opacity},
        bounds,
        rdata->mesh.vbuffer.count * 2,
        rdata->mesh.ibuffer.count,
        false,
        rdata->viewport.sh() > rdata->viewport.sw(),
    };
    auto match = scheduler.schedule(sceneTask, reinterpret_cast<void* const*>(sceneTask->children.data), sceneTask->children.count, req);
    if (!match.matched) {
        auto task = new WgPaintTask(rdata, BlendMethod::Normal);
        sceneTask->children.push(task);
        renderTaskList.push(task);
        scheduler.bindTask(match, task);
        return true;
    }

    if (match.promoted) {
        auto oldTask = static_cast<WgPaintTask*>(match.task);
        auto batchTask = new WgImageBatchTask(static_cast<WgImage*>(oldTask->renderPaint), rdata);
        sceneTask->children[match.taskIndex] = batchTask;
        _replaceTask(renderTaskList, oldTask, batchTask);
        delete oldTask;
        scheduler.bindTask(match, batchTask);
    } else {
        static_cast<WgImageBatchTask*>(match.task)->images.push(rdata);
    }
    return true;
}
