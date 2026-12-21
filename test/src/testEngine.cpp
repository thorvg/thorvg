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

TEST_CASE("Wide Row Coverage", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        const uint32_t w = 6000, h = 40;
        vector<uint32_t> buffer(w * h);
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer.data(), w, w, h, ColorSpace::ARGB8888) == Result::Success);

        // the top edge rises and falls by a pixel every 100 pixels up to x = zigzag, which makes
        // a cell for every pixel of row y, more cells than the box size asks for
        auto shape = [&](uint32_t zigzag, float y, float bottom) {
            auto shape = Shape::gen();
            shape->moveTo(0, y);
            for (uint32_t x = 100; x <= zigzag; x += 100)
                shape->lineTo(x, y + (x / 100) % 2);
            shape->lineTo(w, y);
            shape->lineTo(w, bottom);
            shape->lineTo(0, bottom);
            shape->close();
            shape->fill(255, 255, 255);
            return shape;
        };

        auto wrong = [&](uint32_t y0, uint32_t y1) {
            uint32_t wrong = 0;
            for (auto y = y0; y < y1; ++y) {
                for (uint32_t x = 0; x < w; ++x) {
                    if (buffer[y * w + x] != 0xffffffff) ++wrong;
                }
            }
            return wrong;
        };

        // Case1. A shape drawn before must not leave too small a cell pool for the next one
        auto triangle = Shape::gen();
        REQUIRE(triangle->moveTo(0, 0) == Result::Success);
        REQUIRE(triangle->lineTo(5500, 0) == Result::Success);
        REQUIRE(triangle->lineTo(0, 5) == Result::Success);
        REQUIRE(triangle->close() == Result::Success);
        REQUIRE(triangle->fill(255, 255, 255) == Result::Success);
        REQUIRE(canvas->add(triangle) == Result::Success);
        REQUIRE(canvas->add(shape(5400, 10, h)) == Result::Success);
        REQUIRE(canvas->draw(true) == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
        REQUIRE(wrong(11, h) == 0);

        // Case2. A row of cells over the whole width
        REQUIRE(canvas->remove() == Result::Success);
        REQUIRE(canvas->add(shape(w, 10, h)) == Result::Success);
        REQUIRE(canvas->draw(true) == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
        REQUIRE(wrong(11, h) == 0);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Complex Path Coverage", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        const uint32_t w = 200, h = 200;
        vector<uint32_t> buffer(w * h);
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer.data(), w, w, h, ColorSpace::ARGB8888) == Result::Success);

        auto render = [&](Shape* shape, auto covered) {
            REQUIRE(shape->fill(255, 255, 255) == Result::Success);
            REQUIRE(canvas->remove() == Result::Success);
            REQUIRE(canvas->add(shape) == Result::Success);
            REQUIRE(canvas->draw(true) == Result::Success);
            REQUIRE(canvas->sync() == Result::Success);

            // pixel aligned edges: every pixel is either fully covered or empty
            uint32_t wrong = 0;
            for (uint32_t y = 0; y < h; ++y) {
                for (uint32_t x = 0; x < w; ++x) {
                    if (buffer[y * w + x] != (covered(x, y) ? 0xffffffff : 0)) ++wrong;
                }
            }
            REQUIRE(wrong == 0);
        };

        // Both paths cross every row many times, so the rasterizer keeps their cells in a grid.

        // Case1. 50 vertical bars in one path
        auto bars = Shape::gen();
        for (int i = 0; i < 50; ++i)
            REQUIRE(bars->appendRect(i * 4, 0, 2, h) == Result::Success);
        render(bars, [](uint32_t x, uint32_t) { return x % 4 < 2; });

        // Case2. Another such path on the same cell memory: bars at a different phase crossing every edge,
        // with an even-odd hole over the right half
        auto bars2 = Shape::gen();
        for (int i = 0; i <= 40; ++i)
            REQUIRE(bars2->appendRect(i * 5 - 2, -10, 3, h + 20) == Result::Success);
        REQUIRE(bars2->appendRect(100, -10, w, h + 20) == Result::Success);
        REQUIRE(bars2->fillRule(FillRule::EvenOdd) == Result::Success);
        render(bars2, [](uint32_t x, uint32_t) { return ((x + 2) % 5 < 3) != (x >= 100); });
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
