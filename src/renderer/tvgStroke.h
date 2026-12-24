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

#ifndef _TVG_STROKE_H_
#define _TVG_STROKE_H_

#include "tvgArray.h"

namespace tvg
{

struct RenderPath;

struct StrokeBorder
{
    Array<Point> pts;
    uint8_t* tags = nullptr;
    int32_t start = -1;
    bool movable = false;

    ~StrokeBorder()
    {
        tvg::free(tags);
    }
};

struct StrokeOutline
{
    float angleIn, angleOut;
    Point center;
    float length;
    float subPathAngle;
    Point subPathStart;
    float subPathLength;
    float reach, subPathReach;  // length of the last and the first segment, including curves
    float width;
    float miterlimit;
    StrokeBorder* borders[2];
    StrokeCap cap;
    StrokeJoin join;
    bool firstPt;
    bool closedSubPath;

    bool parse(const Array<PathCommand>& cmds, const Array<Point>& pts);
    void exportOutline(RenderPath& path) const;
};

}  // namespace tvg

#endif  //_TVG_STROKE_H_
