/*
 * Copyright (c) 2023 - 2026 ThorVG project. All rights reserved.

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

#include "tvgGpuTessellator.h"
#include "tvgStroke.h"

namespace tvg
{

// Reserve a whole primitive at once and keep growth amortized across curves.
template<typename T>
static inline void _growFillBuffer(Array<T>& buffer, uint32_t extra)
{
    if (extra <= buffer.reserved - buffer.count) return;
    auto slack = std::min(buffer.count / 2, UINT32_MAX - buffer.count);
    buffer.grow(std::max(extra, slack));
}

GpuFill gpuTessellateFill(const RenderPath& path, Array<Point>& vertices, Array<uint32_t>& indices, float qualityScale)
{
    GpuFill result;
    if (path.pts.count <= 2) return result;

    vertices.reserve(path.pts.count);
    indices.reserve((path.pts.count - 2) * 3);

    GpuConvexProbe probe;
    uint32_t firstIndex = 0;
    uint32_t prevIndex = 0;
    Point firstPt = {};
    Point prevPt = {};
    bool contourClosed = false;

    auto pushVertex = [&](const Point& pt) {
        auto index = vertices.count;
        vertices.data[vertices.count++] = pt;
        if (index == 0) result.bbox.min = result.bbox.max = pt;
        else {
            result.bbox.min = tvg::min(result.bbox.min, pt);
            result.bbox.max = tvg::max(result.bbox.max, pt);
        }
        return index;
    };

    auto addEdge = [&](const Point& pt) {
        probe.addEdge(pt - prevPt);
        auto index = pushVertex(pt);
        if (prevIndex != 0) {
            indices.data[indices.count++] = firstIndex;
            indices.data[indices.count++] = prevIndex;
            indices.data[indices.count++] = index;
        }
        prevIndex = index;
        prevPt = pt;
    };

    auto finishContour = [&]() {
        if (prevIndex == 0 || contourClosed) return;
        probe.addContourClose(firstPt - prevPt);
        contourClosed = true;
    };

    auto pts = path.pts.data;
    for (auto cmd : path.cmds) {
        switch (cmd) {
            case PathCommand::MoveTo: {
                finishContour();
                probe.nextContour();
                _growFillBuffer(vertices, 1);
                firstIndex = pushVertex(*pts);
                firstPt = prevPt = *pts++;
                prevIndex = 0;
                contourClosed = false;
            } break;
            case PathCommand::LineTo: {
                _growFillBuffer(vertices, 1);
                _growFillBuffer(indices, prevIndex ? 3 : 0);
                addEdge(*pts++);
            } break;
            case PathCommand::CubicTo: {
                Bezier curve{pts[-1], pts[0], pts[1], pts[2]};
                if (probe.convex && gpuEdgesCross(curve.start, curve.ctrl1, curve.ctrl2, curve.end)) probe.convex = false;

                auto count = std::max(2u, curve.segments(qualityScale));
                _growFillBuffer(vertices, count);
                _growFillBuffer(indices, count * 3);
                float step = 1.f / count;
                for (uint32_t i = 1; i <= count; ++i) {
                    addEdge(curve.at(step * i));
                }
                prevPt = curve.end;
                pts += 3;
            } break;
            case PathCommand::Close: {
                finishContour();
            } break;
        }
    }
    finishContour();
    result.convex = probe.convex;
    return result;
}

static bool _hasWideClosedCurve(const RenderPath& path, float width)
{
    auto pts = path.pts.data;
    auto start = pts;
    auto first = pts;
    auto firstCmd = path.cmds.begin();
    auto hasCubic = false;

    auto fitsStrokeWidth = [&]() {
        // Endpoints give a lower bound on the curve's span, the control hull an upper bound.
        BBox box{*start, *start};
        auto controls = box;
        auto cmd = firstCmd;
        for (auto pt = first; pt < pts; ++pt) {
            if (*cmd++ == PathCommand::CubicTo) {
                controls.min = tvg::min(controls.min, tvg::min(pt[0], pt[1]));
                controls.max = tvg::max(controls.max, tvg::max(pt[0], pt[1]));
                pt += 2;
            }
            box = {tvg::min(box.min, *pt), tvg::max(box.max, *pt)};
            if (box.w() > width || box.h() > width) return false;
        }
        BBox hull{tvg::min(box.min, controls.min), tvg::max(box.max, controls.max)};
        if (hull.w() <= width && hull.h() <= width) return hull.w() > 0.0f && hull.h() > 0.0f;

        // Only curves with controls outside the current bounds can expand them.
        auto prev = start;
        cmd = firstCmd;
        for (auto pt = first; pt < pts; ++pt) {
            if (*cmd++ == PathCommand::CubicTo) {
                if (!box.inside(pt[0]) || !box.inside(pt[1])) {
                    Bezier::bounds(box, *prev, pt[0], pt[1], pt[2]);
                    if (box.w() > width || box.h() > width) return false;
                }
                pt += 2;
            }
            prev = pt;
        }
        return box.w() > 0.0f && box.h() > 0.0f;
    };

    for (auto cmd = path.cmds.begin(); cmd < path.cmds.end(); ++cmd) {
        switch (*cmd) {
            case PathCommand::MoveTo:
                start = pts++;
                first = pts;
                firstCmd = cmd + 1;
                hasCubic = false;
                break;
            case PathCommand::LineTo:
                ++pts;
                break;
            case PathCommand::CubicTo:
                pts += 3;
                hasCubic = true;
                break;
            case PathCommand::Close:
                if (hasCubic && fitsStrokeWidth()) return true;
                first = pts;
                firstCmd = cmd + 1;
                hasCubic = false;
                break;
        }
    }
    return false;
}

bool gpuStrokeOutline(const RenderShape& shape, const RenderPath& preparedPath, bool dashed, float qualityScale, Array<Point>& vertices, Array<uint32_t>& indices, GpuFill& result)
{
    // Below four pixels, a contour that fits inside the stroke is only a few pixels across, so skip the scan.
    constexpr auto MIN_OUTLINE_WIDTH_PX = 4.0f;
    auto width = shape.strokeWidth();
    if (width * qualityScale < MIN_OUTLINE_WIDTH_PX) return false;

    // Check closure here because dashing can split a closed curve into open pieces after gpuOptimize().
    const auto& path = (dashed || shape.trimpath()) ? preparedPath : shape.path;
    if (!_hasWideClosedCurve(path, width)) return false;

    Array<Point> scaled;
    auto origin = path.pts.first();
    // Prescale magnified paths so small curves survive the stroker's fixed tolerances.
    // Tessellation uses unit scale for prescaled outlines.
    auto outlineScale = 1.0f;
    if (qualityScale > 1.0f && std::isfinite(width * qualityScale)) {
        outlineScale = qualityScale;
        scaled.reserve(path.pts.count);
        for (auto& pt : path.pts) {
            auto sp = (pt - origin) * outlineScale;
            if (!std::isfinite(sp.x) || !std::isfinite(sp.y)) {
                outlineScale = 1.0f;
                break;
            }
            scaled.data[scaled.count++] = sp;
        }
    }

    StrokeBorder borders[2];
    StrokeOutline stroke{};
    stroke.width = width * 0.5f * outlineScale;
    stroke.cap = shape.strokeCap();
    stroke.join = shape.strokeJoin();
    stroke.miterlimit = shape.strokeMiterlimit();
    stroke.borders[0] = &borders[0];
    stroke.borders[1] = &borders[1];

    if (!stroke.parse(path.cmds, outlineScale > 1.0f ? scaled : path.pts)) return false;
    auto& outline = RenderPath::scratch();
    stroke.exportOutline(outline);
    result = gpuTessellateFill(outline, vertices, indices, outlineScale > 1.0f ? 1.0f : qualityScale);
    if (indices.empty()) {
        vertices.clear();
        result = {};
    } else if (outlineScale > 1.0f) {
        auto invScale = 1.0f / outlineScale;
        for (auto& v : vertices) v = v * invScale + origin;
        result.bbox.min = result.bbox.min * invScale + origin;
        result.bbox.max = result.bbox.max * invScale + origin;
    }
    return true;
}

}  // namespace tvg
