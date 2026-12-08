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

#include <thorvg.h>
#include "testEngine.h"
#include "testWgEngine.h"

using namespace tvg;
using namespace std;

#if defined(THORVG_WG_TEST_SUPPORT)

TEST_CASE("WG Basic draw", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::basic(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Image Draw", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::image(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Filling Draw", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::filling(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Image Rotation", "[tvgWgEngine]")
{
    TestWgEngine engine(960, 960);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::imageRotation(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Scene Effects", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::sceneEffects(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Intersection", "[tvgWgEngine]")
{
    TestWgEngine engine(200, 200);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::intersection(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Stroke Update", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::stroke(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif
