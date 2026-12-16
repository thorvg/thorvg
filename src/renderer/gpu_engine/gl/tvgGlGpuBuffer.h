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

#ifndef _TVG_GL_GPU_BUFFER_H_
#define _TVG_GL_GPU_BUFFER_H_

#include "tvgGlCommon.h"
#include "tvgGlStateCache.h"

struct GlGpuBuffer
{
    enum class Target { ARRAY_BUFFER = GL_ARRAY_BUFFER, ELEMENT_ARRAY_BUFFER = GL_ELEMENT_ARRAY_BUFFER};

    GlGpuBuffer();
    ~GlGpuBuffer();
    void updateBufferData(Target target, uint32_t size, const void* data);
    uint32_t getBufferId() { return mGlBufferId; }
    uint32_t mGlBufferId = 0;
};

struct GlStageBuffer
{
    GlStageBuffer();
    ~GlStageBuffer();

    uint32_t push(const void* data, uint32_t size, bool alignGpuOffset = false);
    uint32_t pushAux(const void* data, uint32_t size) { return gpuPush(mAuxBuffer, data, size); }
    uint32_t pushIndex(const void* data, uint32_t size) { return gpuPush(mIndexBuffer, data, size); }
    uint32_t getImageOpacityOffset(uint8_t opacity);
    bool flushToGPU(GlStateCache& state);
    void bind(GlStateCache& state);
    void unbind(GlStateCache& state);
    GLuint getBufferId() { return mGpuBuffer.getBufferId(); }
    GLuint getAuxBufferId() { return mGpuAuxBuffer.getBufferId(); }
    Point* reserveVertex(uint32_t count, uint32_t& offset) { return static_cast<Point*>(gpuReserve(mStageBuffer, count * sizeof(Point), offset)); }
    void* reserveAux(uint32_t size, uint32_t& offset) { return gpuReserve(mAuxBuffer, size, offset); }
    uint32_t* reserveIndex(uint32_t count, uint32_t& offset) { return static_cast<uint32_t*>(gpuReserve(mIndexBuffer, count * sizeof(uint32_t), offset)); }

private:
    void alignOffset(uint32_t size);

    GLuint mVao = 0;
    GlGpuBuffer mGpuBuffer;
    GlGpuBuffer mGpuAuxBuffer;
    GlGpuBuffer mGpuIndexBuffer;
    Array<uint8_t> mStageBuffer;
    Array<uint8_t> mAuxBuffer;
    Array<uint8_t> mIndexBuffer;
    uint32_t mImageOpacityOffsets[UINT8_MAX + 1];
};

#endif /* _TVG_GL_GPU_BUFFER_H_ */
