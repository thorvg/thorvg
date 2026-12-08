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
#include "testGlEngine.h"

using namespace tvg;
using namespace std;

#if defined(THORVG_GL_TEST_SUPPORT)

TEST_CASE("GL Basic draw", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::basic(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Image Draw", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::image(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Filling Draw", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::filling(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Image Rotation", "[tvgGlEngine]")
{
    TestGLEngine engine(960, 960);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::imageRotation(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Scene Effects", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::sceneEffects(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Intersection", "[tvgGlEngine]")
{
    TestGLEngine engine(200, 200);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::intersection(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Stroke Update", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::stroke(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Solid Batch", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        for (uint32_t i = 0; i < 4; ++i) {
            auto shape = Shape::gen();
            shape->appendRect(-98.56f, -98.56f, 200, 200, 0.15f, 0.15f);
            shape->fill(127, 255, 255);
            shape->strokeFill(0, 0, 255);
            shape->strokeWidth(0.045f);
            canvas->add(shape);
        }

        REQUIRE(canvas->draw() == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif
