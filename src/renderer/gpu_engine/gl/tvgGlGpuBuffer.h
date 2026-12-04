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

    uint32_t push(void* data, uint32_t size, bool alignGpuOffset = false);
    uint32_t pushAux(void* data, uint32_t size) { return push(mAuxBuffer, data, size); }
    uint32_t pushIndex(void* data, uint32_t size) { return push(mIndexBuffer, data, size); }
    uint32_t getImageOpacityOffset(uint8_t opacity);
    bool flushToGPU(GlStateCache& state);
    void bind(GlStateCache& state);
    void unbind(GlStateCache& state);
    GLuint getBufferId() { return mGpuBuffer.getBufferId(); }
    GLuint getAuxBufferId() { return mGpuAuxBuffer.getBufferId(); }
    uint32_t reserveVertex(uint32_t size, void** dst) { return reserve(mStageBuffer, size, dst); }
    uint32_t reserveAux(uint32_t size, void** dst) { return reserve(mAuxBuffer, size, dst); }
    uint32_t reserveIndex(uint32_t size, void** dst) { return reserve(mIndexBuffer, size, dst); }

private:
    uint32_t push(Array<uint8_t>& buffer, const void* data, uint32_t size);
    void alignOffset(uint32_t size);
    uint32_t reserve(Array<uint8_t>& buffer, uint32_t size, void** dst);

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
