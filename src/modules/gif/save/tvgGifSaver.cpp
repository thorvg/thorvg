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

#include <cstring>
#include <memory>
#include "tvgStr.h"
#include "tvgMath.h"
#include "tvgGifEncoder.h"
#include "tvgGifSaver.h"

/************************************************************************/
/* Internal Class Implementation                                        */
/************************************************************************/

void GifSaver::run(unsigned tid)
{
    auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
    if (!canvas) return;

    auto w = static_cast<uint32_t>(vsize[0]);
    auto h = static_cast<uint32_t>(vsize[1]);

    buffer = tvg::realloc<uint32_t>(buffer, sizeof(uint32_t) * w * h);
    canvas->target(buffer, w, w, h, ColorSpace::ABGR8888S);
    canvas->add(bg);
    canvas->add(animation->picture());

    auto duration = animation->duration();

    //use the default fps
    if (tvg::zero(fps) || fps < 0.0f) fps = animation->totalFrame() / duration;

    // gif delays are in 1/100 sec and many viewers slow down any delay below 2
    if (fps > 50.0f) fps = 50.0f;

    // spread the frames evenly over the whole duration, the margin absorbs the float error
    auto frames = static_cast<uint32_t>(duration * fps + 0.001f);
    if (frames == 0) frames = 1;

    auto transparent = bg ? false : true;

    GifWriter writer;
    if (!gifBegin(&writer, path, w, h, 1)) {
        TVGERR("GIF_SAVER", "Failed gif encoding");
        return;
    }

    auto begin = 0u;  // in 1/100 sec

    for (auto i = 0u; i < frames; ++i) {
        animation->frame(animation->totalFrame() * i / frames);
        canvas->update();
        if (canvas->draw(true) == tvg::Result::Success) {
            canvas->sync();
        }
        // round the frame end, not the delay, so that the error doesn't pile up
        auto end = static_cast<uint32_t>(duration * 100.0f * (i + 1) / frames + 0.5f);
        if (!gifWriteFrame(&writer, reinterpret_cast<uint8_t*>(buffer), w, h, end - begin, transparent)) {
            TVGERR("GIF_SAVER", "Failed gif encoding");
            break;
        }
        begin = end;
    }

    if (!gifEnd(&writer)) TVGERR("GIF_SAVER", "Failed gif encoding");

    if (bg) {
        bg->unref();
        bg = nullptr;
    }
}


/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

GifSaver::~GifSaver()
{
    close();
}

bool GifSaver::close()
{
    this->done();

    if (bg) bg->unref();
    bg = nullptr;

    //animation holds the picture, it must be 1 at the bottom.
    if (animation && animation->picture()->refCnt() <= 1) delete(animation);
    animation = nullptr;

    tvg::free(path);
    path = nullptr;

    tvg::free(buffer);
    buffer = nullptr;

    return true;
}

Result GifSaver::save(Animation* animation, Paint* bg, const char* filename, TVG_UNUSED uint32_t quality, uint32_t fps)
{
    close();

    auto picture = animation->picture();
    auto x = 0.0f, y = 0.0f;
    picture->bounds(&x, &y, &vsize[0], &vsize[1]);

    //cut off the negative space
    if (x < 0) vsize[0] += x;
    if (y < 0) vsize[1] += y;

    if (vsize[0] < 1.0f || vsize[1] < 1.0f) {
        TVGLOG("GIF_SAVER", "Saving animation(%p) has zero view size.", animation);
        return Result::InsufficientCondition;
    }

    // e.g. a lottie whose out point is before its in point
    if (animation->duration() <= 0.0f) {
        TVGLOG("GIF_SAVER", "Saving animation(%p) has no duration.", animation);
        return Result::InsufficientCondition;
    }

    if (!filename) return Result::InvalidArguments;
    path = duplicate(filename);
    if (!path) return Result::FailedAllocation;

    this->animation = animation;

    if (bg) {
        bg->ref();
        this->bg = bg;
    }
    this->fps = static_cast<float>(fps);

    TaskScheduler::request(this);

    return Result::Success;
}
