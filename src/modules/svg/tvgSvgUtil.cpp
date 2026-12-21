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

#include "tvgStr.h"
#include "tvgSvgUtil.h"

/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

void svgUtilReplace(char** dst, const char* src)
{
    if (!src) return;
    tvg::free(*dst);
    *dst = tvg::duplicate(src);
}

const char* svgUtilSkipWhiteSpace(const char* itr, const char* itrEnd)
{
    while ((itrEnd && itr < itrEnd) || (!itrEnd && *itr != '\0')) {
        if (!isspace((unsigned char)*itr)) break;
        itr++;
    }
    return itr;
}


const char* svgUtilUnskipWhiteSpace(const char* itr, const char* itrStart)
{
    if (itr == itrStart) return itr;
    for (itr--; itr > itrStart; itr--) {
        if (!isspace((unsigned char)*itr)) break;
    }
    return itr + 1;
}
