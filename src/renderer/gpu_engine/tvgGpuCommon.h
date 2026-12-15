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

// Estimate the cost of a partial MSAA resolve in pixels. Budget 1 MiB of
// RGBA8 output for each saved blit to avoid resolving large empty gaps.
static inline uint64_t gpuResolveCost(const RenderRegion& region)
{
    return static_cast<uint64_t>(region.w()) * region.h() + 512 * 512;
}

enum class GpuBatchKind : uint8_t
{
    Single = 0,
    Solid,
    Image,
    Stencil
};

struct GpuBatchKey
{
    RenderRegion viewport = {};
    uintptr_t resource = 0;
    GpuBatchKind kind = GpuBatchKind::Single;
    BlendMethod blend = BlendMethod::Normal;
    uint8_t subMode = 0;
    uint8_t opacity = 255;

    bool operator==(const GpuBatchKey& rhs) const
    {
        return kind == rhs.kind && blend == rhs.blend && subMode == rhs.subMode && opacity == rhs.opacity && resource == rhs.resource && viewport == rhs.viewport;
    }
};

struct GpuBatchRequest
{
    GpuBatchKey key = {};
    RenderRegion bounds = {};
    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
    bool selfDisjoint = false;
    bool ySorted = false;
    bool partialResolve = false;
};

// Track actual draw bounds, including gaps inside their union. The scheduler
// and blend backdrops both need conservative, bounded overlap tests.
struct GpuBatchBounds
{
    RenderRegion region = {};
    Array<RenderRegion> regions;
    bool ySorted = false;

    void reset(const RenderRegion& bounds, bool ySorted);
    bool intersects(const RenderRegion& bounds) const;
    void add(const RenderRegion& bounds);
};

struct GpuBatchSlot
{
    GpuBatchKey key = {};
    GpuBatchBounds bounds;
    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
    uint32_t itemCount = 0;
    bool selfDisjoint = false;
    bool partialResolve = false;
};

struct GpuScheduleMatch
{
    void* task = nullptr;
    uint32_t taskIndex = 0;
    uint8_t slot = 0;
    bool promoted = false;
    bool trackable = false;
};

struct GpuBatchScheduler
{
    static constexpr uint8_t WINDOW_SIZE = 8;

    void reset(void* owner = nullptr);
    GpuScheduleMatch schedule(void* owner, void* const* tasks, uint32_t taskCount, const GpuBatchRequest& req);
    const RenderRegion& bounds(const GpuScheduleMatch& match) const { return slots[match.slot].bounds.region; }
    void bindTask(const GpuScheduleMatch& match, void* task)
    {
        if (match.trackable) slotTasks[match.slot] = task;
    }

    void* owner = nullptr;
    void* slotTasks[WINDOW_SIZE] = {};
    GpuBatchSlot slots[WINDOW_SIZE];
    uint8_t nextSlot = 0;

private:
    static bool canMerge(const GpuBatchSlot& slot, const GpuBatchRequest& req);
    static void commitMerge(GpuBatchSlot& slot, const GpuBatchRequest& req);
    static void initSlot(GpuBatchSlot& slot, const GpuBatchRequest& req);
};

}  // namespace tvg

#endif  //_TVG_GPU_COMMON_H_
