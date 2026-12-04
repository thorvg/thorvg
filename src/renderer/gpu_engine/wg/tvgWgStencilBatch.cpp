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

#include "tvgWgSolidBatch.h"
#include "tvgWgStencilBatch.h"

static bool eligible(const WgShape* rdata, BlendMethod blendMethod, RenderRegion& bounds)
{
    if (blendMethod != BlendMethod::Normal || !rdata->shape.setting.valid) return false;
    if (rdata->convex || rdata->viewport.invalid() || !rdata->clips.empty()) return false;
    if (rdata->shape.mesh.vbuffer.empty() || rdata->shape.mesh.ibuffer.empty() || rdata->bboxMesh.vbuffer.empty() || rdata->bboxMesh.ibuffer.empty()) return false;
    if (rdata->stroke.setting.valid && !rdata->stroke.mesh.ibuffer.empty()) return false;
    return WgSolidBatch::clipBounds(rdata->bbox, rdata->viewport, bounds);
}

bool WgStencilBatch::draw(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgShape* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList)
{
    RenderRegion bounds;
    if (!eligible(rdata, blendMethod, bounds)) return false;

    GpuBatchRequest req = {
        {rdata->viewport, 0, GpuBatchKind::Stencil, blendMethod, static_cast<uint8_t>(rdata->fillRule), 255},
        bounds,
        rdata->shape.mesh.vbuffer.count + rdata->bboxMesh.vbuffer.count,
        rdata->shape.mesh.ibuffer.count + rdata->bboxMesh.ibuffer.count,
        true,
        rdata->viewport.sh() > rdata->viewport.sw(),
    };
    WgSolidBatch::drawShapeBatch(scheduler, sceneTask, rdata, req, true, renderTaskList);
    return true;
}
