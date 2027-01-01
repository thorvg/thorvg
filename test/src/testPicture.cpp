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
#include <fstream>
#include <cstring>
#include "config.h"
#include "testFramework.h"

using namespace tvg;
using namespace std;


TEST_CASE("Picture Creation", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    REQUIRE(picture->type() == Type::Picture);

    Paint::rel(picture);
}

TEST_CASE("Load RAW Data", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    ifstream file(TEST_DIR"/rawimage_200x300.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (200*300));
    file.read(reinterpret_cast<char *>(data), sizeof (uint32_t) * 200 * 300);
    file.close();

    //Negative cases
    REQUIRE(picture->load(nullptr, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::InvalidArguments);
    REQUIRE(picture->load(data, 0, 0, 0, ColorSpace::ARGB8888, true) == Result::InvalidArguments);
    REQUIRE(picture->load(data, 200, 200, 0, ColorSpace::ARGB8888, true) == Result::InvalidArguments);
    REQUIRE(picture->load(data, 0, 0, 300, ColorSpace::ARGB8888, true) == Result::InvalidArguments);

    //Positive cases
    REQUIRE(picture->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);
    auto transfer = (uint32_t*)malloc(sizeof(uint32_t) * 200 * 300);
    memcpy(transfer, data, sizeof(uint32_t) * 200 * 300);
    REQUIRE(picture->load(transfer, 200, 200, 300, ColorSpace::ARGB8888) == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);

    REQUIRE(w == 200);
    REQUIRE(h == 300);

    Paint::rel(picture);

    free(data);
}

TEST_CASE("Picture Size", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::InsufficientCondition);

    //Primary
    ifstream file(TEST_DIR"/rawimage_200x300.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (200*300));
    file.read(reinterpret_cast<char *>(data), sizeof (uint32_t) * 200 * 300);
    file.close();

    REQUIRE(picture->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);

    REQUIRE(picture->size(nullptr, nullptr) == Result::Success);
    REQUIRE(picture->size(100, 100) == Result::Success);
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 100);
    REQUIRE(h == 100);

    free(data);

    //Secondary
    ifstream file2(TEST_DIR"/rawimage_250x375.raw");
    if (!file2.is_open()) return;
    data = (uint32_t*)malloc(sizeof(uint32_t) * (250*375));
    file2.read(reinterpret_cast<char *>(data), sizeof (uint32_t) * 250 * 375);
    file2.close();

    REQUIRE(picture->load(data, 250, 250, 375, ColorSpace::ARGB8888, true) == Result::Success);

    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(picture->size(w, h) == Result::Success);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Picture Origin", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::InsufficientCondition);

    //Primary
    ifstream file(TEST_DIR"/rawimage_200x300.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (200*300));
    file.read(reinterpret_cast<char *>(data), sizeof (uint32_t) * 200 * 300);
    file.close();

    REQUIRE(picture->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);
    REQUIRE(picture->origin(0.0f, 0.0f) == Result::Success);
    REQUIRE(picture->origin(0.5f, 0.5f) == Result::Success);
    REQUIRE(picture->origin(1.0f, 1.0f) == Result::Success);
    REQUIRE(picture->origin(-1.0f, -1.0f) == Result::Success);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Picture Resolver", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::InsufficientCondition);

    //Primary
    ifstream file(TEST_DIR"/rawimage_200x300.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (200*300));
    file.read(reinterpret_cast<char *>(data), sizeof (uint32_t) * 200 * 300);
    file.close();

    auto resolver = [](Paint* paint, const char* src, void *data) -> bool
    {
        return false;
    };

    REQUIRE(picture->resolver(resolver, nullptr) == Result::Success);

    REQUIRE(picture->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Picture Duplication", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Primary
    ifstream file(TEST_DIR"/rawimage_200x300.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (200*300));
    file.read(reinterpret_cast<char *>(data), sizeof (uint32_t) * 200 * 300);
    file.close();

    REQUIRE(picture->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);
    REQUIRE(picture->size(100, 100) == Result::Success);

    auto dup = (Picture*)picture->duplicate();
    REQUIRE(dup);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 100);
    REQUIRE(h == 100);

    free(data);

    Paint::rel(dup);
    Paint::rel(picture);
}

#ifdef THORVG_SVG_LOADER_SUPPORT

TEST_CASE("Load SVG file", "[tvgPicture]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        // for test coverage
        Text::load(TEST_DIR"/PublicSans-Regular.ttf");

        auto picture = Picture::gen();
        REQUIRE(picture);

        //Invalid file
        REQUIRE(picture->load("invalid.svg") == Result::InvalidArguments);

        //Load Svg file
        REQUIRE(picture->load(TEST_DIR"/test1.svg") == Result::Success);
        REQUIRE(picture->load(TEST_DIR"/test2.svg") == Result::Success);
        REQUIRE(picture->load(TEST_DIR"/test3.svg") == Result::Success);
        REQUIRE(picture->load(TEST_DIR"/test4.svg") == Result::Success);
        REQUIRE(picture->load(TEST_DIR"/test5.svg") == Result::Success);

        float w, h;
        REQUIRE(picture->size(&w, &h) == Result::Success);

        Paint::rel(picture);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Load SVG Data", "[tvgPicture]")
{
    static const char* svg = "<svg height=\"1000\" viewBox=\"0 0 1000 1000\" width=\"1000\" xmlns=\"http://www.w3.org/2000/svg\"><path d=\"M.10681413.09784845 1000.0527.01592069V1000.0851L.06005738 999.9983Z\" fill=\"#ffffff\" stroke-width=\"3.910218\"/><g fill=\"#252f35\"><g stroke-width=\"3.864492\"><path d=\"M256.61221 100.51736H752.8963V386.99554H256.61221Z\"/><path d=\"M201.875 100.51736H238.366478V386.99554H201.875Z\"/><path d=\"M771.14203 100.51736H807.633508V386.99554H771.14203Z\"/></g><path d=\"M420.82388 380H588.68467V422.805317H420.82388Z\" stroke-width=\"3.227\"/><path d=\"m420.82403 440.7101v63.94623l167.86079 25.5782V440.7101Z\"/><path d=\"M420.82403 523.07258V673.47362L588.68482 612.59701V548.13942Z\"/></g><g fill=\"#222f35\"><path d=\"M420.82403 691.37851 588.68482 630.5019 589 834H421Z\"/><path d=\"m420.82403 852.52249h167.86079v28.64782H420.82403v-28.64782 0 0\"/><path d=\"m439.06977 879.17031c0 0-14.90282 8.49429-18.24574 15.8161-4.3792 9.59153 0 31.63185 0 31.63185h167.86079c0 0 4.3792-22.04032 0-31.63185-3.34292-7.32181-18.24574-15.8161-18.24574-15.8161z\"/></g><g fill=\"#ffffff\"><path d=\"m280 140h15v55l8 10 8-10v-55h15v60l-23 25-23-25z\"/><path d=\"m335 140v80h45v-50h-25v10h10v30h-15v-57h18v-13z\"/></g></svg>";

    auto picture = Picture::gen();
    REQUIRE(picture);

    //Negative cases
    REQUIRE(picture->load(nullptr, 100, "") == Result::InvalidArguments);
    REQUIRE(picture->load(svg, 0, "") == Result::InvalidArguments);

    //Positive cases
    REQUIRE(picture->load(svg, strlen(svg), "svg") == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 1000);
    REQUIRE(h == 1000);

    Paint::rel(picture);
}

TEST_CASE("SVG Asset Resolver", "[tvgPicture]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        vector<string> resolved;
        auto resolver = [](Paint* p, const char* src, void* data) -> bool {
            static_cast<vector<string>*>(data)->push_back(src);
            static uint32_t pixel = 0xff0000ff;
            return (static_cast<Picture*>(p)->load(&pixel, 1, 1, 1, ColorSpace::ARGB8888, true) == Result::Success);
        };

        auto picture = Picture::gen();
        REQUIRE(picture->resolver(resolver, &resolved) == Result::Success);
        REQUIRE(picture->load(TEST_DIR "/test6.svg") == Result::Success);
        vector<string> fallbackPaths = {TEST_DIR "/image/logo.png", "HTTPS://example.invalid/missing.png", TEST_DIR "/nested.svg"};
#ifndef THORVG_PNG_LOADER_SUPPORT
        fallbackPaths.insert(fallbackPaths.begin(), TEST_DIR "/test.png");
#endif
        REQUIRE(resolved == fallbackPaths);

        resolved.clear();
        auto picture2 = Picture::gen();
        REQUIRE(picture2->resolver(resolver, &resolved, false) == Result::Success);
        REQUIRE(picture2->load(TEST_DIR "/test6.svg") == Result::Success);
        REQUIRE(resolved == vector<string>{TEST_DIR "/test.png", TEST_DIR "/image/logo.png", "HTTPS://example.invalid/missing.png", TEST_DIR "/nested.svg"});

        resolved.clear();
        auto svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"10\" height=\"10\"><image width=\"10\" height=\"10\" href=\"test.png\"/></svg>";
        auto picture3 = Picture::gen();
        REQUIRE(picture3->resolver(resolver, &resolved, false) == Result::Success);
        REQUIRE(picture3->load(svg, strlen(svg), "svg", TEST_DIR "/") == Result::Success);
        REQUIRE(resolved == vector<string>{TEST_DIR "/test.png"});

        Paint::rel(picture);
        Paint::rel(picture2);
        Paint::rel(picture3);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#ifdef THORVG_TTF_LOADER_SUPPORT

TEST_CASE("Load SVG Text White Space", "[tvgPicture]")
{
    static const char* svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 100\">"
                             "<text x=\"0\" y=\"10\">  foo <tspan fill=\"red\">bar</tspan>  baz  </text>"
                             "<text x=\"0\" y=\"20\">a<tspan dy=\"-5\">b  </tspan>  c</text>"
                             "<text x=\"0\" y=\"30\">x <tspan fill=\"red\"> y </tspan></text>"
                             "<text x=\"0\" y=\"40\" xml:space=\"preserve\">p <tspan fill=\"red\"> q</tspan></text>"
                             "<text x=\"0\" y=\"50\"><tspan fill=\"red\">r </tspan>\n</text>"
                             "<text x=\"0\" y=\"60\">s <tspan fill=\"red\"> </tspan></text>"
                             "<text x=\"0\" y=\"70\"><tspan fill=\"red\">t</tspan> </text>"
                             "</svg>";

    REQUIRE(Initializer::init() == Result::Success);
    {
        REQUIRE(Text::load(TEST_DIR "/PublicSans-Regular.ttf") == Result::Success);

        auto picture = Picture::gen();
        REQUIRE(picture);
        REQUIRE(picture->load(svg, strlen(svg), "svg") == Result::Success);

        string runs;
        auto f = [](const tvg::Paint* paint, void* data) -> bool {
            if (paint->type() == Type::Text) {
                auto runs = static_cast<string*>(data);
                *runs += '[';
                *runs += static_cast<const Text*>(paint)->text();
                *runs += ']';
            }
            return true;
        };
        auto accessor = unique_ptr<Accessor>(Accessor::gen());
        REQUIRE(accessor->set(picture, f, &runs) == Result::Success);

        // white space collapses across runs; only the element's own ends are trimmed,
        // and white-space-only runs after its last run with content stay empty
        REQUIRE(runs == "[foo ][bar][ baz][a][b ][c][x ][y][p ][ q][r][][s][][t][]");

        Paint::rel(picture);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Load SVG Text Spacing with a Trailing Space", "[tvgPicture]")
{
    // each pair draws the same glyphs at the same place, with and without a run boundary after a space
    static const char* svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"400\" height=\"400\">"
                             "<text x=\"20\" y=\"60\" font-family=\"PublicSans-Regular\" font-size=\"48\" letter-spacing=\"16\">iW</text>"
                             "<text x=\"20\" y=\"60\" font-family=\"PublicSans-Regular\" font-size=\"48\" letter-spacing=\"16\">iW <tspan x=\"210\">X</tspan></text>"
                             "<text x=\"20\" y=\"60\" font-family=\"PublicSans-Regular\" font-size=\"48\" word-spacing=\"24\">i W</text>"
                             "<text x=\"20\" y=\"60\" font-family=\"PublicSans-Regular\" font-size=\"48\" word-spacing=\"24\">i W <tspan x=\"210\">X</tspan></text>"
                             "<text x=\"20\" y=\"60\" font-family=\"PublicSans-Regular\" font-size=\"48\" letter-spacing=\"16\" word-spacing=\"24\">iW X</text>"
                             "<text x=\"20\" y=\"60\" font-family=\"PublicSans-Regular\" font-size=\"48\" letter-spacing=\"16\" word-spacing=\"24\">iW <tspan fill=\"red\">X</tspan></text>"
                             "</svg>";

    REQUIRE(Initializer::init() == Result::Success);
    {
        REQUIRE(Text::load(TEST_DIR "/PublicSans-Regular.ttf") == Result::Success);

        auto picture = Picture::gen();
        REQUIRE(picture);
        REQUIRE(picture->load(svg, strlen(svg), "svg") == Result::Success);

        // the right edge of the last glyph of every run
        struct Edges
        {
            float x[9] = {};
            int cnt = 0;
        } edges;
        auto f = [](const tvg::Paint* paint, void* data) -> bool {
            if (paint->type() == Type::Text) {
                auto edges = static_cast<Edges*>(data);
                float x, w;
                if (edges->cnt < 9 && const_cast<tvg::Paint*>(paint)->bounds(&x, nullptr, &w, nullptr) == Result::Success) edges->x[edges->cnt] = x + w;
                ++edges->cnt;
            }
            return true;
        };
        auto accessor = unique_ptr<Accessor>(Accessor::gen());
        REQUIRE(accessor->set(picture, f, &edges) == Result::Success);

        // [iW], [iW ][X], [i W], [i W ][X], [iW X], [iW ][X]
        REQUIRE(edges.cnt == 9);
        REQUIRE(edges.x[0] > 20.0f);
        REQUIRE(edges.x[1] == Approx(edges.x[0]).margin(0.1f));
        REQUIRE(edges.x[4] == Approx(edges.x[3]).margin(0.1f));
        REQUIRE(edges.x[8] == Approx(edges.x[6]).margin(0.1f));

        Paint::rel(picture);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif

#endif

#ifdef THORVG_PNG_LOADER_SUPPORT

TEST_CASE("Load PNG file from path", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Invalid file
    REQUIRE(picture->load("invalid.png") == Result::InvalidArguments);

    REQUIRE(picture->load(TEST_DIR"/test.png") == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);

    REQUIRE(w == 511);
    REQUIRE(h == 511);

    Paint::rel(picture);
}

TEST_CASE("Load PNG file from data", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Open file
    ifstream file(TEST_DIR"/test.png", ios::in | ios::binary);
    REQUIRE(file.is_open());
    auto size = sizeof(uint32_t) * (1000*1000);
    auto data = (char*)malloc(size);
    file.read(data, size);
    file.close();

    REQUIRE(picture->load(data, size, "") == Result::Success);
    REQUIRE(picture->load(data, size, "png", "", true) == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 511);
    REQUIRE(h == 511);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Load PNG file and render", "[tvgPicture]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);

        uint32_t buffer[100*100] = {};
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        auto picture = Picture::gen();
        REQUIRE(picture);

        REQUIRE(picture->load(TEST_DIR"/test.png") == Result::Success);
        REQUIRE(picture->load(TEST_DIR "/test2.png") == Result::Success);

        REQUIRE(picture->opacity(192) == Result::Success);
        REQUIRE(picture->scale(5.0) == Result::Success);

        REQUIRE(canvas->add(picture) == Result::Success);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif

#ifdef THORVG_JPG_LOADER_SUPPORT

TEST_CASE("Load JPG file from path", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Invalid file
    REQUIRE(picture->load("invalid.jpg") == Result::InvalidArguments);

    REQUIRE(picture->load(TEST_DIR"/test.jpg") == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);

    REQUIRE(w == 512);
    REQUIRE(h == 512);

    Paint::rel(picture);
}

TEST_CASE("Load JPG file from data", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Open file
    ifstream file(TEST_DIR"/test.jpg", ios::in | ios::binary);
    REQUIRE(file.is_open());
    auto begin = file.tellg();
    file.seekg(0, ios::end);
    auto size = file.tellg() - begin;
    auto data = (char*)malloc(size);
    file.seekg(0, ios::beg);
    file.read(data, size);
    file.close();

    REQUIRE(picture->load(data, size, "") == Result::Success);
    REQUIRE(picture->load(data, size, "jpg", "", true) == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 512);
    REQUIRE(h == 512);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Load JPG file and render", "[tvgPicture]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {

        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);

        uint32_t buffer[100*100] = {};
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        auto picture = Picture::gen();
        REQUIRE(picture);

        REQUIRE(picture->load(TEST_DIR"/test.jpg") == Result::Success);

        REQUIRE(canvas->add(picture) == Result::Success);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif

#ifdef THORVG_WEBP_LOADER_SUPPORT

TEST_CASE("Load WEBP file from path", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Invalid file
    REQUIRE(picture->load("invalid.webp") == Result::InvalidArguments);

    REQUIRE(picture->load(TEST_DIR"/test.webp") == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);

    REQUIRE(w == 511);
    REQUIRE(h == 511);

    Paint::rel(picture);
}

TEST_CASE("Load WEBP file from data", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    //Open file
    ifstream file(TEST_DIR"/test.webp", ios::in | ios::binary);
    REQUIRE(file.is_open());
    auto size = sizeof(uint32_t) * (1000*1000);
    auto data = (char*)malloc(size);
    file.read(data, size);
    file.close();

    REQUIRE(picture->load(data, size, "") == Result::Success);
    REQUIRE(picture->load(data, size, "webp", "", true) == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 511);
    REQUIRE(h == 511);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Load WEBP file and render", "[tvgPicture]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);

        uint32_t buffer[100*100] = {};
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        auto picture = Picture::gen();
        REQUIRE(picture);

        REQUIRE(picture->load(TEST_DIR"/test.webp") == Result::Success);
        REQUIRE(picture->opacity(192) == Result::Success);
        REQUIRE(picture->scale(5.0) == Result::Success);

        REQUIRE(canvas->add(picture) == Result::Success);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Filter Method", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    REQUIRE(picture->filter(FilterMethod::Bilinear) == Result::Success);
    REQUIRE(picture->filter(FilterMethod::Nearest) == Result::Success);

    Paint::rel(picture);
}

#endif

#ifdef THORVG_GIF_LOADER_SUPPORT

TEST_CASE("Load GIF file from path", "[tvgPicture]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);

        uint32_t buffer[100 * 100] = {};
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        auto picture = Picture::gen();
        REQUIRE(picture);

        REQUIRE(picture->load(TEST_DIR "/test.gif") == Result::Success);
        REQUIRE(canvas->add(picture) == Result::Success);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Load GIF file from data", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    // Open file
    ifstream file(TEST_DIR "/test.gif", ios::in | ios::binary);
    REQUIRE(file.is_open());
    auto begin = file.tellg();
    file.seekg(0, ios::end);
    auto size = file.tellg() - begin;
    auto data = (char*)malloc(size);
    file.seekg(0, ios::beg);
    file.read(data, size);
    file.close();

    REQUIRE(picture->load(data, size, "gif", "", true) == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 32);
    REQUIRE(h == 32);

    free(data);

    Paint::rel(picture);
}

TEST_CASE("Load interlaced GIF file", "[tvgPicture]")
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    REQUIRE(picture->load(TEST_DIR "/test2.gif") == Result::Success);

    float w, h;
    REQUIRE(picture->size(&w, &h) == Result::Success);
    REQUIRE(w == 16);
    REQUIRE(h == 16);

    Paint::rel(picture);
}

#endif
