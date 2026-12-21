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

#ifndef _TVG_TEST_ENGINE_H_
#define _TVG_TEST_ENGINE_H_

#include <cstdlib>
#include <fstream>
#include <thorvg.h>
#include "testFramework.h"

namespace engine
{

using namespace tvg;
using namespace std;

inline const vector<MaskMethod>& masks()
{
    static const vector<MaskMethod> masks = {
        MaskMethod::None,
        MaskMethod::Alpha,
        MaskMethod::InvAlpha,
        MaskMethod::Luma,
        MaskMethod::InvLuma,
        MaskMethod::Add,
        MaskMethod::Subtract,
        MaskMethod::Intersect,
        MaskMethod::Difference,
        MaskMethod::Lighten,
        MaskMethod::Darken
    };
    return masks;
}

inline const vector<BlendMethod>& blendMethods()
{
    static const vector<BlendMethod> methods = {
        BlendMethod::Normal,
        BlendMethod::Multiply,
        BlendMethod::Screen,
        BlendMethod::Overlay,
        BlendMethod::Darken,
        BlendMethod::Lighten,
        BlendMethod::ColorDodge,
        BlendMethod::ColorBurn,
        BlendMethod::HardLight,
        BlendMethod::SoftLight,
        BlendMethod::Difference,
        BlendMethod::Hue,
        BlendMethod::Saturation,
        BlendMethod::Color,
        BlendMethod::Luminosity,
        BlendMethod::Add,
        BlendMethod::Composition
    };
    return methods;
}

inline void basic(Canvas* canvas)
{
    auto mask = []() {
        auto mask = Shape::gen();
        mask->appendRect(0, 10, 20, 30, 5, 5);
        mask->opacity(127);
        mask->fill(255, 255, 255);
        return mask;
    };

    for (auto method : blendMethods()) {
        for (auto maskOp : masks()) {
            // Arc Line
            auto shape1 = Shape::gen();
            REQUIRE(shape1->strokeFill(255, 255, 255, 255) == Result::Success);
            REQUIRE(shape1->strokeWidth(2) == Result::Success);
            REQUIRE(shape1->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape1->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape1) == Result::Success);

            // Cubic
            auto shape2 = Shape::gen();
            REQUIRE(shape2->moveTo(50, 25) == Result::Success);
            REQUIRE(shape2->cubicTo(62, 25, 75, 38, 75, 50) == Result::Success);
            REQUIRE(shape2->close() == Result::Success);
            REQUIRE(shape2->strokeFill(255, 0, 0, 125) == Result::Success);
            REQUIRE(shape2->strokeWidth(1) == Result::Success);
            REQUIRE(shape2->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape2->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape2) == Result::Success);

            // Fill
            auto shape3 = Shape::gen();
            REQUIRE(shape3->moveTo(0, 0) == Result::Success);
            REQUIRE(shape3->lineTo(20, 0) == Result::Success);
            REQUIRE(shape3->lineTo(20, 20) == Result::Success);
            REQUIRE(shape3->lineTo(0, 20) == Result::Success);
            REQUIRE(shape3->close() == Result::Success);
            REQUIRE(shape3->fill(255, 255, 255) == Result::Success);
            REQUIRE(shape3->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape3->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape3) == Result::Success);

            // Dashed Line shape
            auto shape4 = Shape::gen();
            float dashPattern[2] = {2.5f, 5.0f};
            REQUIRE(shape4->moveTo(0, 0) == Result::Success);
            REQUIRE(shape4->lineTo(25, 25) == Result::Success);
            REQUIRE(shape4->cubicTo(50, 50, 75, -75, 50, 100) == Result::Success);
            REQUIRE(shape4->close() == Result::Success);
            REQUIRE(shape4->fill(255, 255, 255) == Result::Success);
            REQUIRE(shape4->strokeFill(255, 0, 0, 255) == Result::Success);
            REQUIRE(shape4->strokeWidth(2) == Result::Success);
            REQUIRE(shape4->strokeDash(dashPattern, 2) == Result::Success);
            REQUIRE(shape4->strokeCap(StrokeCap::Round) == Result::Success);
            REQUIRE(shape4->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape4->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape4) == Result::Success);
        }
        REQUIRE(canvas->draw(true) == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
        REQUIRE(canvas->remove() == Result::Success);
    }
}

inline void image(Canvas* canvas)
{
    // raw image
    ifstream file(TEST_DIR "/rawimage_200x300.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (200 * 300));
    file.read(reinterpret_cast<char*>(data), sizeof(uint32_t) * 200 * 300);
    file.close();

    auto mask = []() {
        auto mask = Shape::gen();
        mask->appendRect(0, 10, 20, 30, 5, 5);
        mask->fill(255, 255, 255);
        return mask;
    };

    for (auto method : blendMethods()) {
        for (auto maskOp : masks()) {
            // Non-transformed images
            auto picture = Picture::gen();
            REQUIRE(picture->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);
            REQUIRE(picture->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(picture->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(picture) == Result::Success);

            // Clipped images
            auto picture2 = picture->duplicate();
            REQUIRE(picture2->clip(mask()) == Result::Success);
            REQUIRE(canvas->add(picture2) == Result::Success);

            // Transformed images
            auto picture3 = picture->duplicate();
            REQUIRE(picture3->rotate(45) == Result::Success);
            REQUIRE(canvas->add(picture3) == Result::Success);

            // Up-scaled Image
            auto picture4 = picture->duplicate();
            REQUIRE(picture4->scale(2.0f) == Result::Success);
            REQUIRE(canvas->add(picture4) == Result::Success);

            // Down-scaled Image
            auto picture5 = picture->duplicate();
            REQUIRE(picture5->scale(0.25f) == Result::Success);
            REQUIRE(canvas->add(picture5) == Result::Success);

            // Direct Clipped image
            auto picture6 = Picture::gen();
            REQUIRE(picture6->load(data, 200, 200, 300, ColorSpace::ARGB8888, true) == Result::Success);
            REQUIRE(picture6->clip(mask()) == Result::Success);
            REQUIRE(picture6->blend(method) == Result::Success);
            REQUIRE(canvas->add(picture6) == Result::Success);

            // Scaled Clipped image
            auto picture7 = picture6->duplicate();
            REQUIRE(picture7->scale(2.0f) == Result::Success);
            REQUIRE(canvas->add(picture7) == Result::Success);
        }
        REQUIRE(canvas->draw() == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
        REQUIRE(canvas->remove() == Result::Success);
    }

    free(data);
}

inline void filling(Canvas* canvas)
{
    auto mask = []() {
        auto mask = Shape::gen();
        mask->appendRect(10, 10, 20, 30, 5, 5);
        mask->opacity(127);
        mask->fill(255, 255, 255);
        return mask;
    };

    Fill::ColorStop cs[4] = {
        {0.1f, 0, 0, 0, 0},
        {0.2f, 50, 25, 50, 25},
        {0.5f, 100, 100, 100, 125},
        {0.9f, 255, 255, 255, 255}
    };

    for (auto method : blendMethods()) {
        for (auto maskOp : masks()) {
            // Linear Gradient
            auto linear = LinearGradient::gen();
            REQUIRE(linear->colorStops(cs, 4) == Result::Success);
            REQUIRE(linear->spread(FillSpread::Repeat) == Result::Success);
            REQUIRE(linear->linear(0.0f, 0.0f, 100.0f, 120.0f) == Result::Success);

            auto shape = Shape::gen();
            REQUIRE(shape->appendRect(0, 0, 50, 50, 5, 5) == Result::Success);
            REQUIRE(shape->fill(linear) == Result::Success);
            REQUIRE(shape->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape) == Result::Success);

            // Radial Gradient
            auto radial = RadialGradient::gen();
            REQUIRE(radial->colorStops(cs, 4) == Result::Success);
            REQUIRE(radial->spread(FillSpread::Pad) == Result::Success);
            REQUIRE(radial->radial(50.0f, 50.0f, 50.0f, 50.0f, 50.0f, 0.0f) == Result::Success);

            auto shape2 = Shape::gen();
            REQUIRE(shape2->appendRect(50, 0, 50, 50) == Result::Success);
            REQUIRE(shape2->fill(radial) == Result::Success);
            REQUIRE(shape2->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape2->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape2) == Result::Success);

            // Conic Gradient
            auto conic = ConicGradient::gen();
            REQUIRE(conic->colorStops(cs, 4) == Result::Success);
            REQUIRE(conic->conic(25.0f, 25.0f, 45.0f) == Result::Success);

            auto shape3 = Shape::gen();
            REQUIRE(shape3->appendRect(0, 0, 50, 50, 5, 5) == Result::Success);
            REQUIRE(shape3->fill(conic) == Result::Success);
            REQUIRE(shape3->blend(method) == Result::Success);
            if (maskOp != MaskMethod::None) REQUIRE(shape3->mask(mask(), maskOp) == Result::Success);
            REQUIRE(canvas->add(shape3) == Result::Success);
        }
    }

    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);
}

inline void imageRotation(Canvas* canvas)
{
    auto picture = Picture::gen();
    REQUIRE(picture);

    ifstream file(TEST_DIR "/rawimage_250x375.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (250 * 375));
    file.read(reinterpret_cast<char*>(data), sizeof(uint32_t) * 250 * 375);
    file.close();

    REQUIRE(picture->load(data, 250, 250, 375, ColorSpace::ARGB8888, true) == Result::Success);

    REQUIRE(picture->size(240, 240) == Result::Success);
    REQUIRE(picture->transform({0.572866f, -4.431353f, 336.605835f, 5.198910f, -0.386219f, 30.710693f, 0.0f, 0.0f, 1.0f}) == Result::Success);
    REQUIRE(canvas->add(picture) == Result::Success);

    REQUIRE(canvas->draw(true) == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    free(data);
}

inline void sceneEffects(Canvas* canvas)
{
    auto shape = Shape::gen();
    REQUIRE(shape);
    REQUIRE(shape->appendCircle(50, 50, 30, 30) == Result::Success);
    REQUIRE(shape->fill(0, 255, 0, 255) == Result::Success);

    auto scene = Scene::gen();
    REQUIRE(scene);
    REQUIRE(scene->add(shape) == Result::Success);

    auto picture = tvg::Picture::gen();
    picture->load(TEST_DIR "/test0.svg");

    scene->add(picture);
    REQUIRE(canvas->add(scene) == Result::Success);

    // Gaussian Blur
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::GaussianBlur, 1.5, 0, 0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::GaussianBlur, 1.5, 1, 0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::GaussianBlur, 1.5, 2, 0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Motion Blur
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::MotionBlur, 10.0, 0.0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::MotionBlur, 10.0, 45.0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::MotionBlur, 10.0, 90.0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::MotionBlur, 0.0, 45.0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Drop Shadow
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::DropShadow, 128, 128, 128, 200, 45.0, 5.0, 2.0, 60) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::DropShadow, 128, 128, 128, 200, 45.0, 5.0, 0.0, 60) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Fill
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Fill, 255, 0, 0, 128) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Tint
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Tint, 0, 0, 0, 255, 255, 255, 50.0) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Tritone
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Tritone, 0, 0, 0, 128, 128, 128, 255, 255, 255, 0) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Tritone, 0, 0, 0, 128, 128, 128, 255, 255, 255, 128) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Tritone + Gaussian Blur + Motion Blur + Drop Shadow
    REQUIRE(scene->add(SceneEffect::GaussianBlur, 1.5, 0, 0, 75) == Result::Success);
    REQUIRE(scene->add(SceneEffect::MotionBlur, 10.0, 45.0, 75) == Result::Success);
    REQUIRE(scene->add(SceneEffect::DropShadow, 128, 128, 128, 200, 45.0, 5.0, 2.0, 60) == Result::Success);

    REQUIRE(canvas->add(scene->duplicate()) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);

    // Chained effects
    REQUIRE(scene->add(SceneEffect::Clear) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Fill, 255, 0, 0, 128) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Tint, 0, 0, 0, 255, 255, 255, 50.0) == Result::Success);
    REQUIRE(scene->add(SceneEffect::Tritone, 0, 0, 0, 128, 128, 128, 255, 255, 255, 0) == Result::Success);
    REQUIRE(scene->add(SceneEffect::DropShadow, 128, 128, 128, 200, 225.0, 5.0, 0.0, 60) == Result::Success);
    REQUIRE(scene->add(SceneEffect::GaussianBlur, 1.5, 0, 0, 75) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);
}

inline void intersection(Canvas* canvas)
{
    // Basic rect shape intersection and visibility
    auto rect = Shape::gen();
    REQUIRE(rect);
    REQUIRE(rect->appendRect(50, 50, 100, 100) == Result::Success);
    REQUIRE(rect->fill(255, 0, 0, 255) == Result::Success);

    REQUIRE(canvas->add(rect) == Result::Success);
    REQUIRE(canvas->draw() == Result::Success);

    // Case1. Fully contained
    REQUIRE(rect->intersects(0, 0, 200, 200, true) == true);

    // Case2. Partially overlapping
    REQUIRE(rect->intersects(25, 25, 50, 50, false) == true);
    REQUIRE(rect->intersects(125, 125, 50, 50, false) == true);

    rect->visible(false);

    // Case3. Edge-touching
    REQUIRE(rect->intersects(49, 49, 2, 2, true) == false);
    REQUIRE(rect->intersects(149, 149, 2, 2, false) == true);

    // Case4. Fully separated
    REQUIRE(rect->intersects(0, 0, 25, 25, true) == false);
    REQUIRE(rect->intersects(175, 175, 25, 25, true) == false);

    REQUIRE(canvas->sync() == Result::Success);

    // Fill rule: a circle and a rect in one path, both clockwise, overlapping at x 45..60
    auto gen = [&](FillRule rule) {
        auto shape = Shape::gen();
        REQUIRE(shape->appendCircle(35, 50, 25, 25) == Result::Success);
        REQUIRE(shape->appendRect(45, 25, 50, 50) == Result::Success);
        REQUIRE(shape->fill(255, 255, 255) == Result::Success);
        REQUIRE(shape->fillRule(rule) == Result::Success);
        REQUIRE(canvas->add(shape) == Result::Success);
        return shape;
    };
    auto nonZero = gen(FillRule::NonZero);
    auto evenOdd = gen(FillRule::EvenOdd);
    REQUIRE(canvas->update() == Result::Success);

    // Either rule fills where only one contour covers the point
    REQUIRE(nonZero->intersects(20, 50, 1, 1) == true);
    REQUIRE(evenOdd->intersects(80, 50, 1, 1) == true);

    // The overlap has winding 2: filled with NonZero, a hole with EvenOdd
    REQUIRE(nonZero->intersects(52, 50, 1, 1) == true);
    REQUIRE(evenOdd->intersects(52, 50, 1, 1) == false);

    // This curve spans less than 58px with control points 100px apart.
    auto curve = Shape::gen();
    REQUIRE(curve);
    REQUIRE(curve->moveTo(100, 50) == Result::Success);
    REQUIRE(curve->cubicTo(150, 80, 125, 95, 100, 95) == Result::Success);
    REQUIRE(curve->cubicTo(75, 95, 50, 80, 100, 50) == Result::Success);
    REQUIRE(curve->close() == Result::Success);
    REQUIRE(curve->strokeJoin(StrokeJoin::Round) == Result::Success);
    REQUIRE(curve->strokeWidth(70) == Result::Success);
    REQUIRE(curve->strokeFill(255, 0, 0) == Result::Success);
    REQUIRE(canvas->add(curve) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(curve->intersects(100, 50, 1, 1, false) == true);
    REQUIRE(curve->intersects(100, 70, 1, 1, false) == false);

    // Picture intersection
    ifstream file(TEST_DIR "/rawimage_250x375.raw");
    if (!file.is_open()) return;
    auto data = (uint32_t*)malloc(sizeof(uint32_t) * (250 * 375));
    file.read(reinterpret_cast<char*>(data), sizeof(uint32_t) * 250 * 375);
    file.close();

    auto picture = Picture::gen();
    REQUIRE(picture);
    REQUIRE(picture->load(data, 250, 250, 375, ColorSpace::ARGB8888, true) == Result::Success);
    REQUIRE(picture->size(240, 240) == Result::Success);
    REQUIRE(picture->transform({0.572866f, -4.431353f, 336.605835f, 5.198910f, -0.386219f, 30.710693f, 0.0f, 0.0f, 1.0f}) == Result::Success);
    REQUIRE(canvas->add(picture) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);

    // Case1. Fully contained
    REQUIRE(picture->intersects(0, 0, 200, 200, true) == true);

    // Case2. Partially overlapping
    REQUIRE(picture->intersects(25, 25, 50, 50, false) == true);
    REQUIRE(picture->intersects(125, 125, 50, 50, false) == true);

    // An open path ">" with a stroke and no fill
    auto shape = Shape::gen();
    REQUIRE(shape);
    REQUIRE(shape->moveTo(5, 5) == Result::Success);
    REQUIRE(shape->lineTo(15, 10) == Result::Success);
    REQUIRE(shape->lineTo(5, 15) == Result::Success);
    REQUIRE(shape->strokeWidth(2) == Result::Success);
    REQUIRE(shape->strokeFill(255, 0, 0) == Result::Success);
    REQUIRE(canvas->add(shape) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);

    // Case1. The stroke is hit
    REQUIRE(shape->intersects(10, 7) == true);

    // Case2. The implicitly closed interior is not hit without a fill
    REQUIRE(shape->intersects(8, 10) == false);

    // Case3. The interior is hit once filled
    auto filled = static_cast<Shape*>(shape->duplicate());
    REQUIRE(filled);
    REQUIRE(filled->fill(0, 0, 255) == Result::Success);
    REQUIRE(canvas->add(filled) == Result::Success);
    REQUIRE(canvas->update() == Result::Success);
    REQUIRE(filled->intersects(8, 10) == true);

    REQUIRE(canvas->sync() == Result::Success);

    free(data);
}

inline void stroke(Canvas* canvas)
{
    // Render a frame, so each edit below updates a shape that has already been drawn
    auto render = [&]() {
        REQUIRE(canvas->update() == Result::Success);
        REQUIRE(canvas->draw() == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
    };

    // A stroked rect: 6px left of its edge is outside a 2px stroke, inside a 20px one
    auto rect = Shape::gen();
    REQUIRE(rect);
    REQUIRE(rect->appendRect(40, 40, 20, 20) == Result::Success);
    REQUIRE(rect->strokeFill(255, 0, 0) == Result::Success);
    REQUIRE(rect->strokeWidth(2) == Result::Success);
    REQUIRE(canvas->add(rect) == Result::Success);
    render();
    REQUIRE(rect->intersects(34, 50) == false);

    // Case1. A wider stroke covers the point and grows the bounds
    REQUIRE(rect->strokeWidth(20) == Result::Success);
    render();
    REQUIRE(rect->intersects(34, 50) == true);

    float x, y, w, h;
    REQUIRE(rect->bounds(&x, &y, &w, &h) == Result::Success);
    REQUIRE(w == Approx(40.0f).margin(0.5f));

    // Case2. A narrower stroke no longer covers it
    REQUIRE(rect->strokeWidth(2) == Result::Success);
    render();
    REQUIRE(rect->intersects(34, 50) == false);

    // Case3. A square cap reaches past the end of an open line, a butt cap does not
    auto line = Shape::gen();
    REQUIRE(line);
    REQUIRE(line->moveTo(20, 80) == Result::Success);
    REQUIRE(line->lineTo(80, 80) == Result::Success);
    REQUIRE(line->strokeFill(255, 0, 0) == Result::Success);
    REQUIRE(line->strokeWidth(10) == Result::Success);
    REQUIRE(line->strokeCap(StrokeCap::Butt) == Result::Success);
    REQUIRE(canvas->add(line) == Result::Success);
    render();
    REQUIRE(line->intersects(17, 80) == false);

    REQUIRE(line->strokeCap(StrokeCap::Square) == Result::Success);
    render();
    REQUIRE(line->intersects(17, 80) == true);
}

}  // namespace engine

#endif  // _TVG_TEST_ENGINE_H_
