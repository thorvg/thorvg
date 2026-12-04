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

#ifndef _TVG_GL_BATCHER_H_
#define _TVG_GL_BATCHER_H_

#include "tvgGpuCommon.h"
#include "tvgGlRenderPass.h"
#include "tvgGlRenderTask.h"

struct GlBatcher
{
    void clear() { mScheduler.reset(); }
    void addSolid(GlRenderPass* pass, GlProgram* program, BlendMethod blend, const GlShape& shape, const RenderColor& color, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds);
    void addImage(GlRenderPass* pass, GlProgram* program, BlendMethod blend, const GlImage& image, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds);
    void addStencil(GlRenderPass* pass, GlProgram* stencilProgram, GlProgram* colorProgram, GlStencilMode mode, const GlStencilCoverTask::Item& item);
    void addSingle(GlRenderPass* pass, GlRenderTask* task, BlendMethod blend, bool clipped, const RenderRegion& viewRegion, const RenderRegion& viewBounds);

private:
    void addDraw(GlRenderPass* pass, GlProgram* program, BlendMethod blend, const GlGeometry* geometry, const RenderColor& color, GLuint texId, uint8_t opacity, bool isImage, int32_t depth, const RenderRegion& viewRegion, const RenderRegion& viewBounds);

    GpuBatchScheduler mScheduler;
};

#endif
