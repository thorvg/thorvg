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

#include "tvgGlProgram.h"
#include "tvgGlShaderSrc.h"

// The radial gradient has the longest fragment source.
static constexpr uint32_t GRADIENT_LENGTH = 5301;
static constexpr uint32_t BLEND_LENGTH = 7567;
static constexpr int32_t UNKNOWN_LOCATION = -2;
static constexpr uint32_t UNKNOWN_BINDING = UINT32_MAX;

static const char* const UNIFORM_NAMES[] = {
    "uDepth",
    "uViewMatrix",
    "uSrcTexture",
    "uBlrTexture",
    "uDstTexture",
    "uMaskTexture",
    "uTexture",
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    "uCoverageTexture",
    "uCoverageFloatTexture",
#endif
};

static const char* const UNIFORM_BLOCK_NAMES[] = {
    "Gaussian",
    "Viewport",
    "DropShadow",
    "Params",
    "BlendRegion",
    "GradientInfo",
    "ColorInfo",
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    "TransformInfo",
    "CoverageInfo",
#endif
};

static_assert(sizeof(UNIFORM_NAMES) / sizeof(UNIFORM_NAMES[0]) == static_cast<uint32_t>(GlShaderUniform::Count), "Missing uniform name");
static_assert(sizeof(UNIFORM_BLOCK_NAMES) / sizeof(UNIFORM_BLOCK_NAMES[0]) == static_cast<uint32_t>(GlShaderUniformBlock::Count), "Missing uniform block name");

GlProgram::GlProgram(const char* vertSrc, const char* fragSrc, const char* vertPrefix)
{
    for (auto& location : mUniformLocations)
        location = UNKNOWN_LOCATION;
    for (auto& index : mUniformBlockIndices)
        index = UNKNOWN_LOCATION;
    for (auto& binding : mUniformBlockBindings)
        binding = UNKNOWN_BINDING;
    for (auto& binding : mSamplerBindings)
        binding = -1;

    auto shader = GlShader(vertSrc, fragSrc, vertPrefix);

    // Create the program object
    uint32_t progObj = glCreateProgram();
    assert(progObj);

    glAttachShader(progObj, shader.getVertexShader());
    glAttachShader(progObj, shader.getFragmentShader());

    // Link the program
    glLinkProgram(progObj);

    // Check the link status
    GLint linked;
    glGetProgramiv(progObj, GL_LINK_STATUS, &linked);

    if (!linked) {
        GLint infoLen = 0;
        glGetProgramiv(progObj, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 0)
        {
            auto infoLog = tvg::malloc<char>(sizeof(char) * infoLen);
            glGetProgramInfoLog(progObj, infoLen, NULL, infoLog);
            TVGERR("GL_ENGINE", "Error linking shader: %s", infoLog);
            tvg::free(infoLog);

        }
        glDeleteProgram(progObj);
        progObj = 0;
        assert(0);
    }
    mProgramObj = progObj;
}


GlProgram::~GlProgram()
{
    glDeleteProgram(mProgramObj);
}

int32_t GlProgram::getUniformLocation(GlShaderUniform uniform)
{
    auto index = static_cast<uint32_t>(uniform);
    auto& location = mUniformLocations[index];
    if (location != UNKNOWN_LOCATION) return location;

    GL_CHECK(location = glGetUniformLocation(mProgramObj, UNIFORM_NAMES[index]));
    return location;
}

int32_t GlProgram::getUniformBlockIndex(GlShaderUniformBlock block)
{
    auto type = static_cast<uint32_t>(block);
    auto& index = mUniformBlockIndices[type];
    if (index != UNKNOWN_LOCATION) return index;

    uint32_t blockIndex;
    GL_CHECK(blockIndex = glGetUniformBlockIndex(mProgramObj, UNIFORM_BLOCK_NAMES[type]));
    index = blockIndex == GL_INVALID_INDEX ? -1 : static_cast<int32_t>(blockIndex);
    return index;
}

uint32_t GlProgram::getProgramId()
{
    return mProgramObj;
}

bool GlProgram::setUniformBlockBinding(GlShaderUniformBlock block, uint32_t bindingPoint)
{
    auto blockIndex = getUniformBlockIndex(block);
    if (blockIndex < 0) return false;

    auto& binding = mUniformBlockBindings[static_cast<uint32_t>(block)];
    if (binding != UNKNOWN_BINDING) return binding == bindingPoint;

    GL_CHECK(glUniformBlockBinding(mProgramObj, static_cast<uint32_t>(blockIndex), bindingPoint));
    binding = bindingPoint;
    return true;
}

void GlProgram::setSampler(GlShaderUniform uniform, int32_t textureUnit)
{
    auto location = getUniformLocation(uniform);
    if (location < 0) return;

    auto& binding = mSamplerBindings[static_cast<uint32_t>(uniform)];
    if (binding == textureUnit) return;

    GL_CHECK(glUniform1iv(location, 1, &textureUnit));
    binding = textureUnit;
}

static GlProgram* _shapeProgram(const char* fragSrc, const char* gradientBlock = "", TVG_UNUSED bool blend = false)
{
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    auto tail = blend ? COVERAGE_BLEND_FRAG_MAIN : COVERAGE_FRAG_MAIN;
    auto length = strlen(COVERAGE_FRAG_HEADER) + strlen(fragSrc) + strlen(tail) + 1;
    auto source = tvg::malloc<char>(length);
    snprintf(source, length, "%s%s%s", COVERAGE_FRAG_HEADER, fragSrc, tail);
    const char* vertexDefine = "";
    if (*gradientBlock) vertexDefine = STR_COVERAGE_GRADIENT;
    else if (fragSrc == IMAGE_FRAG_SHADER) vertexDefine = STR_COVERAGE_IMAGE;
    else if (!blend) vertexDefine = "#define COVERAGE_BATCH\n";

    auto vertexLength = strlen(COVERAGE_VERT_SHADER) + strlen(vertexDefine) + 1;
    auto vertex = tvg::malloc<char>(vertexLength);
    snprintf(vertex, vertexLength, "%s%s", vertexDefine, COVERAGE_VERT_SHADER);
    auto program = new GlProgram(vertex, source, gradientBlock);
    tvg::free(vertex);
    tvg::free(source);
    return program;
#else
    return new GlProgram(*gradientBlock ? STR_GRADIENT_VERT_BODY : COLOR_VERT_SHADER, fragSrc, gradientBlock);
#endif
}

void GlPrograms::init()
{
    if (!mPrograms.empty()) return;
    mPrograms.reserve(ProgramCount);

    auto gradient = [&](const char* block, const char* functions) {
        char frag[GRADIENT_LENGTH];
        snprintf(frag, sizeof(frag), "%s%s%s%s%s",
                 STR_GRADIENT_FRAG_COMMON_VARIABLES, block,
                 STR_GRADIENT_FRAG_COMMON_FUNCTIONS, functions, STR_GRADIENT_MAIN);
        mPrograms.push(_shapeProgram(frag, block));
    };

    mPrograms.push(_shapeProgram(COLOR_FRAG_SHADER));
    gradient(STR_LINEAR_GRADIENT_BLOCK, STR_LINEAR_GRADIENT_FUNCTIONS);
    gradient(STR_RADIAL_GRADIENT_BLOCK, STR_RADIAL_GRADIENT_FUNCTIONS);
    gradient(STR_CONIC_GRADIENT_BLOCK, STR_CONIC_GRADIENT_FUNCTIONS);
    mPrograms.push(new GlProgram(IMAGE_VERT_SHADER, IMAGE_FRAG_SHADER));
#ifdef THORVG_ANALYTIC_AA_SUPPORT
    mPrograms.push(_shapeProgram(IMAGE_FRAG_SHADER));
#endif

    // Mask programs follow MaskMethod, starting at Alpha.
    const char* masks[] = {
        MASK_ALPHA_FRAG_SHADER,
        MASK_INV_ALPHA_FRAG_SHADER,
        MASK_LUMA_FRAG_SHADER,
        MASK_INV_LUMA_FRAG_SHADER,
        MASK_ADD_FRAG_SHADER,
        MASK_SUB_FRAG_SHADER,
        MASK_INTERSECT_FRAG_SHADER,
        MASK_DIFF_FRAG_SHADER,
        MASK_LIGHTEN_FRAG_SHADER,
        MASK_DARKEN_FRAG_SHADER,
    };
    static_assert(sizeof(masks) / sizeof(masks[0]) == uint32_t(MaskMethod::Darken), "Missing mask shader");
    for (auto frag : masks)
        mPrograms.push(new GlProgram(MASK_VERT_SHADER, frag));

    mPrograms.push(new GlProgram(STENCIL_VERT_SHADER, STENCIL_FRAG_SHADER));
    mPrograms.push(new GlProgram(BLIT_VERT_SHADER, BLIT_FRAG_SHADER));

    // Reserve custom blend programs for each source.
    while (mPrograms.count < ProgramCount)
        mPrograms.push(nullptr);
}

void GlPrograms::release()
{
    for (auto p : mPrograms)
        delete (p);
    mPrograms.clear();
}

GlProgram* GlPrograms::mask(MaskMethod method) const
{
    if (method == MaskMethod::None || method > MaskMethod::Darken) return nullptr;
    return mPrograms[Mask + uint32_t(method) - 1];
}

GlProgram* GlPrograms::blend(BlendMethod method, GlBlendSource source)
{
    static const char* const shaderFunc[] = {
        MULTIPLY_BLEND_FRAG,
        OVERLAY_BLEND_FRAG,
        DARKEN_BLEND_FRAG,
        LIGHTEN_BLEND_FRAG,
        COLOR_DODGE_BLEND_FRAG,
        COLOR_BURN_BLEND_FRAG,
        HARD_LIGHT_BLEND_FRAG,
        SOFT_LIGHT_BLEND_FRAG,
        DIFFERENCE_BLEND_FRAG,
        HUE_BLEND_FRAG,
        SATURATION_BLEND_FRAG,
        COLOR_BLEND_FRAG,
        LUMINOSITY_BLEND_FRAG,
    };
    static_assert(sizeof(shaderFunc) / sizeof(shaderFunc[0]) == BlendShaderCount, "Missing blend shader");

    // Native Normal, Screen, Exclusion and Add have no custom shader slots.
    auto methodInd = uint32_t(method) - 1 - (method > BlendMethod::Screen) - (method > BlendMethod::Exclusion);
    auto shaderInd = Blend + uint32_t(source) * BlendShaderCount + methodInd;

    auto& program = mPrograms[shaderInd];
    if (program) return program;

    const char* lumHelper = "";
    const char* satHelper = "";
    if (method == BlendMethod::Hue) {
        lumHelper = BLEND_FRAG_LUM_HELPER;
        satHelper = BLEND_FRAG_SAT_HELPER;
    } else if ((method == BlendMethod::Saturation) || (method == BlendMethod::Color) || (method == BlendMethod::Luminosity)) {
        lumHelper = BLEND_FRAG_LUM_HELPER;
    }

    char frag[BLEND_LENGTH];
    if (source == GlBlendSource::Image || source == GlBlendSource::Scene) {
        auto header = source == GlBlendSource::Image ? BLEND_IMAGE_FRAG_HEADER : BLEND_SCENE_FRAG_HEADER;
        snprintf(frag, sizeof(frag), "%s%s%s%s", header, lumHelper, satHelper, shaderFunc[methodInd]);
        program = new GlProgram(BLIT_VERT_SHADER, frag);
    } else if (source == GlBlendSource::Solid) {
        snprintf(frag, sizeof(frag), "%s%s%s%s", BLEND_SHAPE_SOLID_FRAG_HEADER, lumHelper, satHelper, shaderFunc[methodInd]);
        program = _shapeProgram(frag, "", true);
    } else {
        const char* block;
        const char* functions;
        switch (source) {
            case GlBlendSource::LinearGradient:
                block = STR_LINEAR_GRADIENT_BLOCK;
                functions = STR_LINEAR_GRADIENT_FUNCTIONS;
                break;
            case GlBlendSource::RadialGradient:
                block = STR_RADIAL_GRADIENT_BLOCK;
                functions = STR_RADIAL_GRADIENT_FUNCTIONS;
                break;
            case GlBlendSource::ConicGradient:
                block = STR_CONIC_GRADIENT_BLOCK;
                functions = STR_CONIC_GRADIENT_FUNCTIONS;
                break;
            default: return nullptr;
        }
        snprintf(frag, sizeof(frag), "%s%s%s%s%s%s%s%s",
                 STR_GRADIENT_FRAG_COMMON_VARIABLES, block,
                 STR_GRADIENT_FRAG_COMMON_FUNCTIONS, functions,
                 BLEND_SHAPE_GRADIENT_FRAG_HEADER, lumHelper, satHelper, shaderFunc[methodInd]);
        program = _shapeProgram(frag, block, true);
    }
    return program;
}
