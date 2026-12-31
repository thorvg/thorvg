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

#include "tvgResource.h"

HoldInterpolator TvgResource::holdInterp;

TvgResource::~TvgResource()
{
    for (auto& interp : interps) delete (interp.p);
    for (auto asset : assets) delete (asset);

    tvg::free(path);
}

TvgInterpolator* TvgResource::interpolator(unsigned long id)
{
    for (auto& interp : interps) {
        if (interp.id == id) return &interp;
    }
    TVGERR("TVG", "unexpected interpolator!");
    return nullptr;
}

TvgAsset* TvgResource::asset(unsigned long id)
{
    for (auto asset : assets) {
        if (asset->id == id) return asset;
    }
    TVGERR("TVG", "unexpected asset!");
    return nullptr;
}