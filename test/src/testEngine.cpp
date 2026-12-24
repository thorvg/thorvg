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
#include "testEngine.h"
#include "testGlEngine.h"
#include "testWgEngine.h"

using namespace tvg;
using namespace std;

#ifdef THORVG_CPU_ENGINE_SUPPORT

TEST_CASE("Basic draw", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888S) == Result::Success);

        engine::basic(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Image Draw", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::image(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Filling Draw", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::filling(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Image Rotation", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        const uint32_t cw = 960;
        const uint32_t ch = 960;
        vector<uint32_t> buffer(static_cast<size_t>(cw) * ch);
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer.data(), cw, ch, cw, ColorSpace::ARGB8888) == Result::Success);

        engine::imageRotation(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Intersection", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[200 * 200] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 200, 200, 200, ColorSpace::ARGB8888) == Result::Success);

        engine::intersection(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Scene Effects", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::sceneEffects(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Stroke Update", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::stroke(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif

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

TEST_CASE("GL Coverage Intersection Regions", "[tvgGlEngine]")
{
    TestGLEngine engine;
    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = std::unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        auto shape = Shape::gen();
        REQUIRE(shape->moveTo(70.75f, 10) == Result::Success);
        REQUIRE(shape->lineTo(70.75f, 70.75f) == Result::Success);
        REQUIRE(shape->lineTo(10, 70.75f) == Result::Success);
        REQUIRE(shape->close() == Result::Success);
        REQUIRE(shape->appendRect(42, 42, 18, 18) == Result::Success);
        REQUIRE(shape->fillRule(FillRule::EvenOdd) == Result::Success);
        REQUIRE(shape->fill(255, 255, 255) == Result::Success);
        REQUIRE(canvas->add(shape) == Result::Success);
        REQUIRE(canvas->update() == Result::Success);

#ifdef THORVG_ANALYTIC_AA_SUPPORT
        REQUIRE(shape->intersects(41, 38));
#endif
        REQUIRE_FALSE(shape->intersects(40, 38));
        REQUIRE_FALSE(shape->intersects(44, 46, 15, 5));
        REQUIRE(shape->intersects(44, 46, 18, 3));

        uint32_t pixel = 0xffffffff;
        auto clipped = Picture::gen();
        REQUIRE(clipped->load(&pixel, 1, 1, 1, ColorSpace::ARGB8888, true) == Result::Success);
        REQUIRE(clipped->transform({20, -20, 32, 20, 20, 12, 0, 0, 1}) == Result::Success);
        auto clip = Shape::gen();
        REQUIRE(clip->appendCircle(42, 26, 10, 10) == Result::Success);
        REQUIRE(clipped->clip(clip) == Result::Success);
        REQUIRE(canvas->add(clipped) == Result::Success);
        REQUIRE(canvas->update() == Result::Success);
        REQUIRE(clipped->intersects(42, 25, 1, 1, true));
        REQUIRE_FALSE(clipped->intersects(49, 22, 1, 1, true));
        REQUIRE_FALSE(clipped->intersects(22, 32, 1, 1, true));

        auto outside = clipped->duplicate();
        REQUIRE(outside);
        auto disjoint = Shape::gen();
        REQUIRE(disjoint->appendCircle(15, 15, 2, 2) == Result::Success);
        REQUIRE(outside->clip(disjoint) == Result::Success);
        REQUIRE(canvas->add(outside) == Result::Success);
        REQUIRE(canvas->update() == Result::Success);
        REQUIRE_FALSE(outside->intersects(0, 0, 64, 64, true));

        REQUIRE(canvas->sync() == Result::Success);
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
