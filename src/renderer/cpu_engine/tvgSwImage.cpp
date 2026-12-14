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

#include "tvgMath.h"
#include "tvgSwCommon.h"

/************************************************************************/
/* Internal Class Implementation                                        */
/************************************************************************/

static SwOutline* _genOutline(SwImage& image, SwMpool* mpool, unsigned tid)
{
    auto outline = mpool->outline(tid);
    auto& path = *const_cast<RenderPath*>(outline->path);
    path.pts.reserve(4);
    path.cmds.reserve(5);

    auto w = static_cast<float>(image.w);
    auto h = static_cast<float>(image.h);

    path.moveTo({0.0f, 0.0f});
    path.lineTo({w, 0.0f});
    path.lineTo({w, h});
    path.lineTo({0.0f, h});
    path.close();

    outline->fillRule = FillRule::NonZero;

    return outline;
}

/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

void SwImageScaler::prepare(const Matrix& transform, const RenderRegion& bbox)
{
    columns.clear();
    Matrix itransform;
    if (!inverse(&transform, &itransform)) return;

    columns.reserve(bbox.w());
    xMin = bbox.xMin;
    scaleY = itransform.e22;
    offsetY = itransform.e23;
    radius = image.filter == FilterMethod::Bilinear && image.scale < 0.5f ? uint32_t(0.5f / image.scale) : 0;

    // axis-aligned scaling maps every scanline to the same source columns
    for (auto x = bbox.xMin; x < bbox.xMax; ++x) {
        auto sx = x * itransform.e11 + itransform.e13 - 0.49f;
        if (sx <= -0.5f || uint32_t(sx + 0.5f) >= image.w) {
            if (!columns.empty()) break;
            ++xMin;
            continue;
        }
        auto& column = columns.data[columns.count++];
        column.x = uint32_t(sx);
        if (image.filter == FilterMethod::Nearest) continue;
        if (radius) {
            auto end = std::min(column.x + radius, image.w);
            column.x = column.x > radius ? column.x - radius : 0;
            column.width = end - column.x;
        } else {
            column.weight = sx > 0.0f ? uint8_t((sx - column.x) * 255.0f) : 0;
        }
    }
}

bool SwImageScaler::row(int32_t x, int32_t y, Row& row) const
{
    auto sy = y * scaleY + offsetY - 0.49f;
    if (sy <= -0.5f || uint32_t(sy + 0.5f) >= image.h) return false;

    row.column = columns.data + (x - xMin);
    if (radius) {
        auto center = uint32_t(nearbyint(sy));
        auto start = center > radius ? center - radius : 0;
        row.src = image.buf32 + start * image.stride;
        row.height = std::min(center + radius, image.h) - start;
    } else {
        auto ry = uint32_t(sy);
        row.src = image.buf32 + ry * image.stride;
        if (image.filter == FilterMethod::Bilinear) {
            row.next = ry + 1 < image.h ? row.src + image.stride : row.src;
            row.weight = sy > 0.0f ? uint8_t((sy - ry) * 255.0f) : 0;
        }
    }
    return true;
}

bool imagePrepare(SwImage& image, const Matrix& transform, const RenderRegion& clipBox, RenderRegion& renderBox, SwMpool* mpool, unsigned tid)
{
    if (tvg::zero(transform.e12) && tvg::zero(transform.e21)) {  // axis-aligned
        if (tvg::equal(transform.e11, 1.0f) && tvg::equal(transform.e22, 1.0f)) {
            image.method = SwImage::Method::Direct;
            image.ox = -static_cast<int32_t>(nearbyint(transform.e13));
            image.oy = -static_cast<int32_t>(nearbyint(transform.e23));
        } else {
            image.method = SwImage::Method::Scaled;
            image.scale = scaling(transform);
        }
    } else {
        image.method = SwImage::Method::Texmap;
    }

    image.outline = _genOutline(image, mpool, tid);
    if (!image.outline) return false;

    BBox bbox;
    utilExport(image.outline, transform, bbox);
    return utilBBox(bbox, clipBox, renderBox, image.method == SwImage::Method::Direct);
}

bool imageGenRle(SwImage& image, const RenderRegion& renderBox, SwMpool* mpool, unsigned tid, bool antiAlias)
{
    image.rle = rleRender(image.rle, image.outline, renderBox, mpool, tid, antiAlias);
    return image.rle ? true : false;
}

void imageReset(SwImage& image)
{
    rleReset(image.rle);
}

void imageFree(SwImage& image)
{
    rleFree(image.rle);
    image.rle = nullptr;
}
