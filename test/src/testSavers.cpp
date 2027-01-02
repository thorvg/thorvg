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
#include <cstdio>
#include "config.h"
#include "testFramework.h"

using namespace tvg;
using namespace std;

TEST_CASE("Saver Creation", "[tvgSavers]")
{
    auto saver = unique_ptr<Saver>(Saver::gen());
    REQUIRE(saver);
}

#if defined(THORVG_GIF_SAVER_SUPPORT) && defined(THORVG_LOTTIE_LOADER_SUPPORT)

TEST_CASE("Save a lottie into gif", "[tvgSavers]") {
    REQUIRE(Initializer::init() == Result::Success);
    {
        auto animation = Animation::gen();
        auto picture = animation->picture();
        REQUIRE(picture->load(TEST_DIR"/test.lot") == Result::Success);
        REQUIRE(picture->size(100, 100) == Result::Success);

        auto bg = Shape::gen();
        REQUIRE(bg->fill(255, 255, 255) == Result::Success);
        REQUIRE(bg->appendRect(0, 0, 100, 100) == Result::Success);

        auto saver =  unique_ptr<Saver>(Saver::gen());
        REQUIRE(saver);

        REQUIRE(saver->background(bg) == Result::Success);
        REQUIRE(saver->save(animation, TEST_DIR"/test_saved.gif") == Result::Success);
        REQUIRE(saver->sync() == Result::Success);
        REQUIRE(remove(TEST_DIR"/test_saved.gif") == 0);
    }
    REQUIRE(Initializer::term() == Result::Success);
}
#endif

#if defined(THORVG_GIF_SAVER_SUPPORT) && defined(THORVG_GIF_LOADER_SUPPORT) && defined(THORVG_LOTTIE_LOADER_SUPPORT)

TEST_CASE("Keep the duration of a lottie in gif", "[tvgSavers]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        struct Case
        {
            const char* path;
            uint32_t fps;
            float frames;
        };

        // 3 seconds each, test2 has 30 fps and test8 has 60 fps, which is lowered to 50 fps
        Case cases[] = {{TEST_DIR "/test2.lot", 0, 90.0f}, {TEST_DIR "/test2.lot", 24, 72.0f}, {TEST_DIR "/test2.lot", 25, 75.0f}, {TEST_DIR "/test8.lot", 0, 150.0f}, {TEST_DIR "/test8.lot", 60, 150.0f}};

        for (auto& c : cases) {
            auto animation = Animation::gen();
            REQUIRE(animation->picture()->load(c.path) == Result::Success);
            REQUIRE(animation->picture()->size(20, 20) == Result::Success);
            auto duration = animation->duration();

            auto saver = unique_ptr<Saver>(Saver::gen());
            REQUIRE(saver->save(animation, TEST_DIR "/test_saved.gif", 100, c.fps) == Result::Success);
            REQUIRE(saver->sync() == Result::Success);

            auto saved = unique_ptr<Animation>(Animation::gen());
            REQUIRE(saved->picture()->load(TEST_DIR "/test_saved.gif") == Result::Success);
            REQUIRE(remove(TEST_DIR "/test_saved.gif") == 0);
            REQUIRE(saved->duration() == Approx(duration).margin(0.005f));
            REQUIRE(saved->totalFrame() == Approx(c.frames).margin(0.001f));
        }
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Reject a lottie with a negative duration in gif", "[tvgSavers]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        string json = R"({"v":"5.5.0","fr":30,"ip":90,"op":0,"w":10,"h":10,"layers":[]})";

        auto animation = Animation::gen();
        REQUIRE(animation->picture()->load(json.c_str(), json.size(), "lot", nullptr, true) == Result::Success);
        REQUIRE(animation->duration() < 0.0f);

        auto saver = unique_ptr<Saver>(Saver::gen());
        REQUIRE(saver->save(animation, TEST_DIR "/test_saved.gif") == Result::InsufficientCondition);
        REQUIRE(saver->sync() == Result::InsufficientCondition);
    }
    REQUIRE(Initializer::term() == Result::Success);
}
#endif

#if defined(THORVG_PNG_SAVER_SUPPORT) && defined(THORVG_CPU_ENGINE_SUPPORT)

TEST_CASE("Save a shape into png", "[tvgSavers]") {
    REQUIRE(Initializer::init() == Result::Success);
    {
        auto bg = Shape::gen();
        REQUIRE(bg->fill(255, 255, 255) == Result::Success);
        REQUIRE(bg->appendRect(10, 20, 80, 60) == Result::Success);

        auto saver = unique_ptr<Saver>(Saver::gen());
        REQUIRE(saver);
        REQUIRE(saver->background(bg) == Result::Success);

        for (auto quality : {0u, 50u, 100u}) {
            auto shape = Shape::gen();
            REQUIRE(shape->appendRect(10, 20, 80, 60) == Result::Success);
            REQUIRE(shape->fill(0, 128, 255, 128) == Result::Success);
            REQUIRE(saver->save(shape, TEST_DIR"/test_saved.png", quality) == Result::Success);
            REQUIRE(saver->sync() == Result::Success);
            REQUIRE(remove(TEST_DIR"/test_saved.png") == 0);
        }
    }
    REQUIRE(Initializer::term() == Result::Success);
}
#endif
