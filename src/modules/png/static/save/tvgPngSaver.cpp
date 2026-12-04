/*
 * Copyright (c) 2026 the ThorVG project. All rights reserved.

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
#include "tvgStr.h"
#include "tvgLoader.h"
#include "tvgPngEncoder.h"
#include "tvgPngSaver.h"

/************************************************************************/
/* Internal Class Implementation                                        */
/************************************************************************/

void PngSaver::run(TVG_UNUSED unsigned tid)
{
    if (!pngEncode(path, buffer, size[0], size[1], cs, quality)) TVGERR("PNG_SAVER", "Failed png encoding");
}

Result PngSaver::rasterize(SwCanvas* canvas, Paint* paint, Paint* bg)
{
    // hold the paint in a scene to shift its origin to the canvas origin without touching its own transform
    auto scene = Scene::gen();
    scene->add(paint);
    if (bg) canvas->add(bg->duplicate());
    canvas->add(scene);

    // dummy setup for acquiring the paint geometry
    uint32_t dummy = 0;
    if (canvas->target(&dummy, 1, 1, 1, cs) != Result::Success) return Result::Unknown;
    canvas->update();

    float x, y, w, h;
    auto ret = paint->bounds(&x, &y, &w, &h);
    canvas->sync();
    if (ret != Result::Success) return ret;

    BBox bbox = {{floorf(x), floorf(y)}, {ceilf(x + w), ceilf(y + h)}};
    w = bbox.max.x - bbox.min.x;
    h = bbox.max.y - bbox.min.y;
    if (w < 1.0f || h < 1.0f) return Result::InsufficientCondition;

    size[0] = static_cast<uint32_t>(w);
    size[1] = static_cast<uint32_t>(h);

    scene->translate(-bbox.min.x, -bbox.min.y);

    buffer = tvg::calloc<uint32_t>(sizeof(uint32_t), size[0] * size[1]);
    if (!buffer) return Result::MemoryCorruption;

    canvas->target(buffer, size[0], size[0], size[1], cs);
    canvas->draw();
    canvas->sync();

    return Result::Success;
}

/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

PngSaver::~PngSaver()
{
    close();
}

bool PngSaver::close()
{
    this->done();

    tvg::free(path);
    path = nullptr;

    tvg::free(buffer);
    buffer = nullptr;

    return true;
}

Result PngSaver::save(Paint* paint, Paint* bg, const char* filename, uint32_t quality)
{
    // preserve cs for avoding any bitmap data conversion
    auto cs = BitmapLoader::cs.load();
    this->cs = (cs == ColorSpace::ABGR8888 || cs == ColorSpace::ABGR8888S) ? ColorSpace::ABGR8888S : ColorSpace::ARGB8888S;

    auto canvas = SwCanvas::gen();
    if (!canvas) return Result::NonSupport;

    auto ret = rasterize(canvas, paint->duplicate(), bg);
    delete (canvas);

    if (ret != Result::Success) return ret;
    Paint::rel(paint);

    this->path = duplicate(filename);
    this->quality = quality;

    TaskScheduler::request(this);

    return Result::Success;
}
