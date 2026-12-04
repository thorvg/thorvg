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

// Rasterize on the caller thread: in run(), the rendering tasks could wait for the very worker that runs this saver.
bool PngSaver::rasterize(SwCanvas* canvas, Paint* paint, Paint* bg)
{
    // hold the paint in a scene to shift its origin to the canvas origin without touching its own transform
    auto scene = Scene::gen();
    if (scene->add(paint) != Result::Success || canvas->add(scene) != Result::Success) {
        Paint::rel(scene);
        return false;
    }

    // the bounds cover the stroke joins and caps only once the paint has been updated by a canvas
    uint32_t dummy = 0;
    if (canvas->target(&dummy, 1, 1, 1, cs) != Result::Success || canvas->update() != Result::Success) return false;

    float x, y, w, h;
    auto ret = paint->bounds(&x, &y, &w, &h);
    canvas->sync();

    if (ret != Result::Success) {
        TVGLOG("PNG_SAVER", "Saving paint(%p) has no valid bounds.", paint);
        return false;
    }

    // snap the bounds to the pixel grid
    auto left = floorf(x);
    auto top = floorf(y);
    auto right = ceilf(x + w);
    auto bottom = ceilf(y + h);

    // reject invalid(NaN, infinite) or too large sizes
    constexpr float LIMIT = 65536.0f;
    if (!(right - left >= 1.0f) || !(bottom - top >= 1.0f) || right - left > LIMIT || bottom - top > LIMIT) {
        TVGLOG("PNG_SAVER", "Saving paint(%p) has an invalid view size.", paint);
        return false;
    }

    // reject the image that can't be encoded before allocating its buffer: the raw image data is limited to 31 bits
    auto iw = static_cast<uint32_t>(right - left);
    auto ih = static_cast<uint32_t>(bottom - top);
    if (static_cast<uint64_t>(iw) * ih * 4 + ih > 0x7fffffffu) {
        TVGLOG("PNG_SAVER", "Saving paint(%p) is too large to be encoded.", paint);
        return false;
    }

    buffer = tvg::malloc<uint32_t>(sizeof(uint32_t) * iw * ih);

    // the background shares the paint space. Draw a copy since the original stays bound to the first renderer that draws it.
    if (bg) {
        auto dup = bg->duplicate();
        if (!dup || scene->add(dup, paint) != Result::Success) {
            Paint::rel(dup);
            return false;
        }
    }
    scene->translate(-left, -top);

    if (canvas->target(buffer, iw, iw, ih, cs) != Result::Success) return false;

    if (canvas->draw(true) != Result::Success || canvas->sync() != Result::Success) {
        TVGERR("PNG_SAVER", "Failed rendering");
        return false;
    }

    size[0] = iw;
    size[1] = ih;

    return true;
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

bool PngSaver::save(Paint* paint, Paint* bg, const char* filename, uint32_t quality)
{
    close();

    if (!filename) return false;

    // the paint is rasterized by the software canvas
    auto canvas = SwCanvas::gen();
    if (!canvas) return false;

    // follow the channel order of the loaded bitmaps, otherwise the canvas converts the pixels they share with other pictures in place
    auto bcs = BitmapLoader::cs.load();
    cs = (bcs == ColorSpace::ABGR8888 || bcs == ColorSpace::ABGR8888S) ? ColorSpace::ABGR8888S : ColorSpace::ARGB8888S;

    // draw a copy since the paint may be bound to the renderer of another canvas. The caller releases the paint on failure.
    auto ret = rasterize(canvas, paint->duplicate(), bg);
    delete (canvas);

    if (!ret) return false;

    // only the pixels are encoded from here on
    Paint::rel(paint);

    this->path = duplicate(filename);
    this->quality = quality;

    TaskScheduler::request(this);

    return true;
}

bool PngSaver::save(TVG_UNUSED Animation* animation, TVG_UNUSED Paint* bg, TVG_UNUSED const char* filename, TVG_UNUSED uint32_t quality, TVG_UNUSED uint32_t fps)
{
    TVGLOG("PNG_SAVER", "Animation is not supported.");
    return false;
}
