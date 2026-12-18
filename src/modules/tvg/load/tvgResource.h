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

#ifndef _TVG_RESOURCE_H_
#define _TVG_RESOURCE_H_

#include "tvgArray.h"
#include "tvgInterpolator.h"

struct TvgAsset
{
    enum Type {Src = 0, B64};
    unsigned long id;
    Type type;
    TvgAsset(Type type) : type(type) {}
    virtual ~TvgAsset() = default;
};

struct TvgB64 : TvgAsset
{
    char* d = nullptr;  // decoded data
    char* f = nullptr;  // format
    uint32_t size = 0;

    TvgB64() : TvgAsset(Type::B64) {}
    ~TvgB64()
    {
        tvg::free(d);
        tvg::free(f);
    }
};

struct TvgSrc : TvgAsset
{
    char* d = nullptr;  // path
    TvgSrc() : TvgAsset(Type::Src) {}
    ~TvgSrc() { tvg::free(d); }
};

struct TvgInterpolator
{
    unsigned long id;
    Interpolator* p;
};

struct TvgResource
{
    static HoldInterpolator holdInterp;  // used one globally

    char* path;
    Array<TvgInterpolator> interps;
    Array<TvgAsset*> assets;

    TvgResource(char* path) : path(path) {}
    ~TvgResource();
    TvgInterpolator* interpolator(unsigned long id);
    TvgAsset* asset(unsigned long id);
};

#endif  // _TVG_RESOURCE_H_