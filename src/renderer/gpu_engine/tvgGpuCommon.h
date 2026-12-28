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

#ifndef _TVG_GPU_COMMON_H_
#define _TVG_GPU_COMMON_H_

#include "tvgMath.h"
#include "tvgRender.h"

namespace tvg
{

enum class GpuOptimizeResult : uint8_t
{
    Normal,
    Thin,
    SkipFill
};

bool gpuSmallShape(const RenderShape& shape);
GpuOptimizeResult gpuOptimize(const RenderShape& shape, const Matrix& matrix, RenderPath& fill, RenderPath& stroke);
RenderRegion gpuTransformBounds(const RenderRegion& bounds, const Matrix& matrix);
RenderRegion gpuQuadBounds(const Point& lt, const Point& lb, const Point& rt, const Point& rb);
bool gpuEdgesCross(const Point& p0, const Point& p1, const Point& p2, const Point& p3);
bool gpuStrokeDash(const RenderShape& rs, RenderPath& out, const Matrix* transform);
uint32_t gpuArcSegmentsCnt(float arcAngle, float pixelRadius);
Matrix gpuConicTransform(const Point& center, float angle);

constexpr float GPU_ARC_TOLERANCE = 0.25f;

static inline StrokeJoin gpuCubicJoin(const Point& prevDir, const Point& dir, float pixelRadius)
{
    return length2(dir - prevDir) * pixelRadius <= 2.0f * GPU_ARC_TOLERANCE ? StrokeJoin::Bevel : StrokeJoin::Round;
}

bool gpuPointInTriangle(const Point& p, const Point& a, const Point& b, const Point& c);
bool gpuPointInAnyMesh(const Point& p, const Point* vertices, const uint32_t* indices, uint32_t count);
bool gpuPointInFillMesh(const Point& p, const Point* vertices, const uint32_t* indices, uint32_t count, FillRule rule);
bool gpuPointInQuad(const Point& p, const Point (&triangle)[6]);

// Conservative triangle-fan safety check
// The fill is emitted as (v0,v1,v2), (v0,v2,v3), (v0,v3,v4), ...
// Usage:
// 1. Setup: default-construct `ConvexProbe probe` for one tessellation pass.
// 2. Feed one contour at a time: call `nextContour()` on MoveTo, then stream
//    each contour edge with `addEdge(curr - prev)`, and finish with
//    `addContourClose(first - prev)` on Close. For cubic segments, callers may
//    pre-reject looping control polygons with `gpuEdgesCross(start, ctrl1, ctrl2, end)`.
// 3. Read `probe.convex` as the result. `true` means the contour stayed within
//    the cheap triangle-fan fast-path assumptions; `false` means fall back.
// Cost: O(1) work per edge and O(1) memory.
struct GpuConvexProbe
{
    bool convex = true;
    int8_t winding = 0;
    Point firstEdge = {};
    Point prevEdge = {};
    int8_t prevXDir = 0;
    int8_t prevYDir = 0;
    uint8_t xDirChanges = 0;
    uint8_t yDirChanges = 0;
    uint8_t reversals = 0;
    bool contourHasEdges = false;

    void nextContour()
    {
        if (contourHasEdges) convex = false;
        resetContour();
    }

    void addContourClose(const Point& edge)
    {
        addEdge(edge);
        if (convex && !zero(firstEdge)) addEdge(firstEdge);
    }

    void addEdge(const Point& edge);

private:
    enum : uint8_t
    {
        MaxAxisDirChanges = 3,
        MaxCollinearReversals = 2
    };

    void resetContour()
    {
        firstEdge = {};
        prevEdge = {};
        prevXDir = prevYDir = 0;
        xDirChanges = yDirChanges = 0;
        reversals = 0;
        contourHasEdges = false;
    }

    void updateDir(float value, int8_t& prevDir, uint8_t& changes);
};

static inline bool gpuNativeBlend(BlendMethod method)
{
    return method == BlendMethod::Normal || method == BlendMethod::Screen || method == BlendMethod::Exclusion || method == BlendMethod::Add;
}

void* gpuReserve(Array<uint8_t>& buffer, uint32_t size, uint32_t& offset);
uint32_t gpuPush(Array<uint8_t>& buffer, const void* data, uint32_t size);
void gpuAppendMesh(const Array<Point>& points, const Array<uint32_t>& indices, Point*& dstPoints, uint32_t*& dstIndices, uint32_t base);

struct GpuBatch
{
    enum Type : uint8_t
    {
        Single,
        Solid,
        Image,
        Stencil
    };

    Type type = Single;
    BlendMethod blend = BlendMethod::Normal;
    uint8_t mode = 0;
    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
    union {
        const Matrix* transform = nullptr;
        uintptr_t resource;
    };
    RenderRegion viewport = {};

    bool compatible(const GpuBatch& rhs) const;
};

// Track actual draw bounds, including gaps inside their union.
struct GpuBatchBounds
{
    RenderRegion region = {};
    Array<RenderRegion> regions;

    void reset(const RenderRegion& bounds, bool ySorted);
    bool intersects(const RenderRegion& bounds) const;
    void add(const RenderRegion& bounds, bool detailed);

private:
    uint32_t maxSpan = 0;
    bool ySorted = false;

    int32_t start(const RenderRegion& bounds) const { return ySorted ? bounds.yMin : bounds.xMin; }
    uint32_t upperBound(int64_t min) const;
};

struct GpuBatchScheduler
{
    struct Slot
    {
        GpuBatch batch;
        GpuBatchBounds bounds;
        uint32_t index;
        uint32_t count;

        const Slot* append(const GpuBatch& draw)
        {
            batch.vertexCount += draw.vertexCount;
            batch.indexCount += draw.indexCount;
            ++count;
            return this;
        }
    };

    // Try the last task without bounds. On a miss, call schedule() with valid bounds.
    const Slot* tryAppend(uint32_t index, const GpuBatch& batch);
    // If schedule() returns nullptr, the caller must append a new task at index.
    const Slot* schedule(uint32_t index, const GpuBatch& batch, const RenderRegion& bounds);
    // Reset when switching task lists.
    void reset() { first = next = 0; }
    void clear();

private:
    bool tracksRegions(const Slot& slot) const;

    static constexpr uint32_t WINDOW_SIZE = 8;
    Slot slots[WINDOW_SIZE];
    uint32_t first = 0;
    uint32_t next = 0;
};

}  // namespace tvg

#endif  //_TVG_GPU_COMMON_H_
