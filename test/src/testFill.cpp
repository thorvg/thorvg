/*
 * Copyright (c) 2021 - 2026 ThorVG project. All rights reserved.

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

#include <thorvg.h>
#include "config.h"
#include "testFramework.h"

using namespace tvg;
using namespace std;


TEST_CASE("Filling Creation", "[tvgFill]")
{
    auto linear = unique_ptr<LinearGradient>(LinearGradient::gen());
    REQUIRE(linear);

    REQUIRE(linear->type() == Type::LinearGradient);
    
    auto radial = unique_ptr<RadialGradient>(RadialGradient::gen());
    REQUIRE(radial);

    REQUIRE(radial->type() == Type::RadialGradient);

    auto conic = unique_ptr<ConicGradient>(ConicGradient::gen());
    REQUIRE(conic);

    REQUIRE(conic->type() == Type::ConicGradient);
}

TEST_CASE("Common Filling", "[tvgFill]")
{
    auto fill = LinearGradient::gen();
    REQUIRE(fill);

    //Options
    REQUIRE(fill->spread() == FillSpread::Pad);
    REQUIRE(fill->spread(FillSpread::Pad) == Result::Success);
    REQUIRE(fill->spread(FillSpread::Reflect) == Result::Success);
    REQUIRE(fill->spread(FillSpread::Repeat) == Result::Success);
    REQUIRE(fill->spread() == FillSpread::Repeat);

    //ColorStops
    const Fill::ColorStop* cs = nullptr;
    REQUIRE(fill->colorStops() == 0);
    REQUIRE(fill->colorStops(&cs) == 0);
    REQUIRE(cs == nullptr);

    Fill::ColorStop cs2[4] = {
        {0.0f, 0, 0, 0, 0},
        {0.2f, 50, 25, 50, 25},
        {0.5f, 100, 100, 100, 125},
        {1.0f, 255, 255, 255, 255}
    };

    REQUIRE(fill->colorStops(nullptr, 4) == Result::InvalidArguments);
    REQUIRE(fill->colorStops(cs2, 0) == Result::InvalidArguments);
    REQUIRE(fill->colorStops(cs2, 4) == Result::Success);
    REQUIRE(fill->colorStops(&cs) == 4);

    for (int i = 0; i < 4; ++i) {
        REQUIRE(cs[i].offset == cs2[i].offset);
        REQUIRE(cs[i].r == cs2[i].r);
        REQUIRE(cs[i].g == cs2[i].g);
        REQUIRE(cs[i].b == cs2[i].b);
    };

    //Reset ColorStop
    REQUIRE(fill->colorStops(nullptr, 0) == Result::Success);
    REQUIRE(fill->colorStops(&cs) == 0);

    //Set to Shape
    auto shape = Shape::gen();
    REQUIRE(shape);

    REQUIRE(shape->fill(fill) == Result::Success);
    REQUIRE(shape->fill() == fill);

    Paint::rel(shape);
}

TEST_CASE("Fill Transformation", "[tvgFill]")
{
    auto fill = unique_ptr<LinearGradient>(LinearGradient::gen());
    REQUIRE(fill);

    //no transformation
    auto mGet = fill->transform();
    REQUIRE(mGet.e11 == Approx(1.0f).margin(0.000001));
    REQUIRE(mGet.e12 == Approx(0.0f).margin(0.000001));
    REQUIRE(mGet.e13 == Approx(0.0f).margin(0.000001));
    REQUIRE(mGet.e21 == Approx(0.0f).margin(0.000001));
    REQUIRE(mGet.e22 == Approx(1.0f).margin(0.000001));
    REQUIRE(mGet.e23 == Approx(0.0f).margin(0.000001));
    REQUIRE(mGet.e31 == Approx(0.0f).margin(0.000001));
    REQUIRE(mGet.e32 == Approx(0.0f).margin(0.000001));
    REQUIRE(mGet.e33 == Approx(1.0f).margin(0.000001));

    auto mSet = Matrix{1.1f, 2.2f, 3.3f, 4.4f, 5.5f, 6.6f, -7.7f, -8.8f, -9.9f};
    REQUIRE(fill->transform(mSet) == Result::Success);

    //transformation was set
    mGet = fill->transform();
    REQUIRE(mGet.e11 == Approx(mSet.e11).margin(0.000001));
    REQUIRE(mGet.e12 == Approx(mSet.e12).margin(0.000001));
    REQUIRE(mGet.e13 == Approx(mSet.e13).margin(0.000001));
    REQUIRE(mGet.e21 == Approx(mSet.e21).margin(0.000001));
    REQUIRE(mGet.e22 == Approx(mSet.e22).margin(0.000001));
    REQUIRE(mGet.e23 == Approx(mSet.e23).margin(0.000001));
    REQUIRE(mGet.e31 == Approx(mSet.e31).margin(0.000001));
    REQUIRE(mGet.e32 == Approx(mSet.e32).margin(0.000001));
    REQUIRE(mGet.e33 == Approx(mSet.e33).margin(0.000001));
}

TEST_CASE("Linear Filling", "[tvgFill]")
{
    auto fill = unique_ptr<LinearGradient>(LinearGradient::gen());
    REQUIRE(fill);

    float x1, y1, x2, y2;

    REQUIRE(fill->linear(nullptr, nullptr, nullptr, nullptr) == Result::Success);
    REQUIRE(fill->linear(0, 0, 0, 0) == Result::Success);

    REQUIRE(fill->linear(&x1, nullptr, &x2, nullptr) == Result::Success);
    REQUIRE(x1 == 0.0f);
    REQUIRE(x2 == 0.0f);

    REQUIRE(fill->linear(-1.0f, -1.0f, 100.0f, 100.0f) == Result::Success);
    REQUIRE(fill->linear(&x1, &y1, &x2, &y2) == Result::Success);
    REQUIRE(x1 == -1.0f);
    REQUIRE(y1 == -1.0f);
    REQUIRE(x2 == 100.0f);
    REQUIRE(y2 == 100.0f);
}

TEST_CASE("Radial Filling", "[tvgFill]")
{
    auto fill = unique_ptr<RadialGradient>(RadialGradient::gen());
    REQUIRE(fill);

    float cx, cy, r, fx, fy, fr;

    REQUIRE(fill->radial(0, 0, -1, 0, 0, 0) == Result::InvalidArguments);
    REQUIRE(fill->radial(0, 0, 0, 0, 0, -1) == Result::InvalidArguments);
    REQUIRE(fill->radial(nullptr, nullptr, nullptr) == Result::Success);
    REQUIRE(fill->radial(100, 120, 50, 10, 20, 5) == Result::Success);

    REQUIRE(fill->radial(&cx, nullptr, &r) == Result::Success);
    REQUIRE(cx == 100.0f);
    REQUIRE(r == 50.0f);

    REQUIRE(fill->radial(nullptr, &cy, nullptr, &fx, &fy, &fr) == Result::Success);
    REQUIRE(cy == 120);
    REQUIRE(fx == 10);
    REQUIRE(fy == 20);
    REQUIRE(fr == 5);

    REQUIRE(fill->radial(0, 0, 0, 0, 0, 0) == Result::Success);
    REQUIRE(fill->radial(&cx, &cy, &r, &fx, &fy, &fr) == Result::Success);
    REQUIRE(cx == 0.0f);
    REQUIRE(cy == 0.0f);
    REQUIRE(r == 0.0f);
    REQUIRE(fx == 0.0f);
    REQUIRE(fy == 0.0f);
    REQUIRE(fr == 0.0f);
}

TEST_CASE("Conic Filling", "[tvgFill]")
{
    auto fill = unique_ptr<ConicGradient>(ConicGradient::gen());
    REQUIRE(fill);

    float cx, cy, angle;
    REQUIRE(fill->conic(nullptr, nullptr, nullptr) == Result::Success);
    REQUIRE(fill->conic(&cx, &cy, &angle) == Result::Success);
    REQUIRE(cx == Approx(0.0f).margin(0.000001));
    REQUIRE(cy == Approx(0.0f).margin(0.000001));
    REQUIRE(angle == Approx(0.0f).margin(0.000001));

    REQUIRE(fill->conic(-10.0f, 20.0f, -45.0f) == Result::Success);
    REQUIRE(fill->conic(&cx, nullptr, &angle) == Result::Success);
    REQUIRE(cx == Approx(-10.0f).margin(0.000001));
    REQUIRE(angle == Approx(-45.0f).margin(0.000001));
    REQUIRE(fill->conic(nullptr, &cy) == Result::Success);
    REQUIRE(cy == Approx(20.0f).margin(0.000001));

    REQUIRE(fill->conic(100.0f, 120.0f) == Result::Success);
    REQUIRE(fill->conic(&cx, &cy, &angle) == Result::Success);
    REQUIRE(cx == Approx(100.0f).margin(0.000001));
    REQUIRE(cy == Approx(120.0f).margin(0.000001));
    REQUIRE(angle == Approx(0.0f).margin(0.000001));
}

TEST_CASE("Linear Filling Duplication", "[tvgFill]")
{
    auto fill = unique_ptr<LinearGradient>(LinearGradient::gen());
    REQUIRE(fill);

    //Setup
    Fill::ColorStop cs[4] = {
        {0.0f, 0, 0, 0, 0},
        {0.2f, 50, 25, 50, 25},
        {0.5f, 100, 100, 100, 125},
        {1.0f, 255, 255, 255, 255}
    };

    REQUIRE(fill->colorStops(cs, 4) == Result::Success);
    REQUIRE(fill->spread(FillSpread::Reflect) == Result::Success);
    REQUIRE(fill->linear(-10.0f, 10.0f, 100.0f, 120.0f) == Result::Success);

    auto m = Matrix{1.1f, 2.2f, 3.3f, 4.4f, 5.5f, 6.6f, -7.7f, -8.8f, -9.9f};
    REQUIRE(fill->transform(m) == Result::Success);

    //Duplication
    auto dup = unique_ptr<LinearGradient>((LinearGradient*)fill->duplicate());
    REQUIRE(dup);

    REQUIRE(dup->spread() == FillSpread::Reflect);

    float x1, y1, x2, y2;
    REQUIRE(fill->linear(&x1, &y1, &x2, &y2) == Result::Success);
    REQUIRE(x1 == -10.0f);
    REQUIRE(y1 == 10.0f);
    REQUIRE(x2 == 100.0f);
    REQUIRE(y2 == 120.0f);

    const Fill::ColorStop* cs2 = nullptr;
    REQUIRE(fill->colorStops(&cs2) == 4);

    for (int i = 0; i < 4; ++i) {
        REQUIRE(cs[i].offset == cs2[i].offset);
        REQUIRE(cs[i].r == cs2[i].r);
        REQUIRE(cs[i].g == cs2[i].g);
        REQUIRE(cs[i].b == cs2[i].b);
    }

    auto mDup = dup->transform();
    REQUIRE(mDup.e11 == Approx(m.e11).margin(0.000001));
    REQUIRE(mDup.e12 == Approx(m.e12).margin(0.000001));
    REQUIRE(mDup.e13 == Approx(m.e13).margin(0.000001));
    REQUIRE(mDup.e21 == Approx(m.e21).margin(0.000001));
    REQUIRE(mDup.e22 == Approx(m.e22).margin(0.000001));
    REQUIRE(mDup.e23 == Approx(m.e23).margin(0.000001));
    REQUIRE(mDup.e31 == Approx(m.e31).margin(0.000001));
    REQUIRE(mDup.e32 == Approx(m.e32).margin(0.000001));
    REQUIRE(mDup.e33 == Approx(m.e33).margin(0.000001));
}

TEST_CASE("Radial Filling Duplication", "[tvgFill]")
{
    auto fill = unique_ptr<RadialGradient>(RadialGradient::gen());
    REQUIRE(fill);

    //Setup
    Fill::ColorStop cs[4] = {
        {0.0f, 0, 0, 0, 0},
        {0.2f, 50, 25, 50, 25},
        {0.5f, 100, 100, 100, 125},
        {1.0f, 255, 255, 255, 255}
    };

    REQUIRE(fill->colorStops(cs, 4) == Result::Success);
    REQUIRE(fill->spread(FillSpread::Reflect) == Result::Success);
    REQUIRE(fill->radial(100.0f, 120.0f, 50.0f, 10.0f, 20.0f, 5.0f) == Result::Success);

    auto m = Matrix{1.1f, 2.2f, 3.3f, 4.4f, 5.5f, 6.6f, -7.7f, -8.8f, -9.9f};
    REQUIRE(fill->transform(m) == Result::Success);

    //Duplication
    auto dup = unique_ptr<RadialGradient>((RadialGradient*)fill->duplicate());
    REQUIRE(dup);

    REQUIRE(dup->spread() == FillSpread::Reflect);

    float cx, cy, r, fx, fy, fr;
    REQUIRE(dup->radial(&cx, &cy, &r, &fx, &fy, &fr) == Result::Success);
    REQUIRE(cx == 100.0f);
    REQUIRE(cy == 120.0f);
    REQUIRE(r == 50.0f);
    REQUIRE(fx == 10.0f);
    REQUIRE(fy == 20.0f);
    REQUIRE(fr == 5.0f);

    const Fill::ColorStop* cs2 = nullptr;
    REQUIRE(fill->colorStops(&cs2) == 4);

    for (int i = 0; i < 4; ++i) {
        REQUIRE(cs[i].offset == cs2[i].offset);
        REQUIRE(cs[i].r == cs2[i].r);
        REQUIRE(cs[i].g == cs2[i].g);
        REQUIRE(cs[i].b == cs2[i].b);
    }

    auto mDup = dup->transform();
    REQUIRE(mDup.e11 == Approx(m.e11).margin(0.000001));
    REQUIRE(mDup.e12 == Approx(m.e12).margin(0.000001));
    REQUIRE(mDup.e13 == Approx(m.e13).margin(0.000001));
    REQUIRE(mDup.e21 == Approx(m.e21).margin(0.000001));
    REQUIRE(mDup.e22 == Approx(m.e22).margin(0.000001));
    REQUIRE(mDup.e23 == Approx(m.e23).margin(0.000001));
    REQUIRE(mDup.e31 == Approx(m.e31).margin(0.000001));
    REQUIRE(mDup.e32 == Approx(m.e32).margin(0.000001));
    REQUIRE(mDup.e33 == Approx(m.e33).margin(0.000001));
}

TEST_CASE("Conic Filling Duplication", "[tvgFill]")
{
    auto fill = unique_ptr<ConicGradient>(ConicGradient::gen());
    REQUIRE(fill);

    const Fill::ColorStop stops[] = {{0.0f, 50, 25, 100, 128}, {1.0f, 100, 200, 50, 255}};
    const auto transform = Matrix{2.0f, 0.5f, 10.0f, -0.25f, 1.0f, 20.0f, 0.0f, 0.0f, 1.0f};
    REQUIRE(fill->colorStops(stops, 2) == Result::Success);
    REQUIRE(fill->conic(100.0f, 120.0f, 45.0f) == Result::Success);
    REQUIRE(fill->transform(transform) == Result::Success);

    auto dup = unique_ptr<Fill>(fill->duplicate());
    REQUIRE(dup);
    REQUIRE(dup->type() == Type::ConicGradient);
    REQUIRE(dup->spread() == FillSpread::Pad);

    float cx, cy, angle;
    REQUIRE(static_cast<ConicGradient*>(dup.get())->conic(&cx, &cy, &angle) == Result::Success);
    REQUIRE(cx == Approx(100.0f).margin(0.000001));
    REQUIRE(cy == Approx(120.0f).margin(0.000001));
    REQUIRE(angle == Approx(45.0f).margin(0.000001));

    const Fill::ColorStop* copied = nullptr;
    REQUIRE(dup->colorStops(&copied) == 2);
    REQUIRE(copied);
    for (uint32_t i = 0; i < 2; ++i) {
        REQUIRE(copied[i].offset == Approx(stops[i].offset).margin(0.000001));
        REQUIRE(copied[i].r == stops[i].r);
        REQUIRE(copied[i].g == stops[i].g);
        REQUIRE(copied[i].b == stops[i].b);
    }

    const auto m = dup->transform();
    REQUIRE(m.e11 == Approx(transform.e11).margin(0.000001));
    REQUIRE(m.e12 == Approx(transform.e12).margin(0.000001));
    REQUIRE(m.e13 == Approx(transform.e13).margin(0.000001));
    REQUIRE(m.e21 == Approx(transform.e21).margin(0.000001));
    REQUIRE(m.e22 == Approx(transform.e22).margin(0.000001));
    REQUIRE(m.e23 == Approx(transform.e23).margin(0.000001));
    REQUIRE(m.e31 == Approx(transform.e31).margin(0.000001));
    REQUIRE(m.e32 == Approx(transform.e32).margin(0.000001));
    REQUIRE(m.e33 == Approx(transform.e33).margin(0.000001));
}
