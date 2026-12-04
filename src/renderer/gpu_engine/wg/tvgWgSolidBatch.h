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

#ifndef _TVG_WG_SOLID_BATCH_H_
#define _TVG_WG_SOLID_BATCH_H_

#include "tvgGpuCommon.h"
#include "tvgWgRenderTask.h"

struct WgSolidBatch
{
    static bool clipBounds(const BBox& bbox, const RenderRegion& viewport, RenderRegion& bounds);
    static bool imageBounds(const WgImage* rdata, RenderRegion& bounds);
    static void drawShapeBatch(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgShape* rdata, const GpuBatchRequest& req, bool stencilBatch, Array<WgRenderTask*>& renderTaskList);
    static bool draw(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgShape* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList);
    static bool draw(GpuBatchScheduler& scheduler, WgSceneTask* sceneTask, WgImage* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList);
};

#endif  // _TVG_WG_SOLID_BATCH_H_
