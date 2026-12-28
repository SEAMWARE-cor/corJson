#ifndef CORJSON_RENDER_SIZE_H_
#define CORJSON_RENDER_SIZE_H_

//
// FILE            corJsonRenderSize.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2021 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include "corJson/CorJson.h"       // CorJson struct



// -----------------------------------------------------------------------------
//
// corJsonEscapeLen - the rendered length of each byte of a string: 1, 2 (\" \\ \n ...), 6 (\u00XX); 0 for the NUL
//
extern const unsigned char corJsonEscapeLen[256];



// -----------------------------------------------------------------------------
//
// corJsonRenderSize - calculate size needed for JSON render of a CorNode
//
// The size of the buffer to give corJsonRender, the NUL included. INT_MAX: the text does not fit an int - not to be rendered.
//
extern int corJsonRenderSize(CorJson* corJsonP, CorNode* nodeP);



// -----------------------------------------------------------------------------
//
// corJsonFastRenderSize - as corJsonRenderSize, for corJsonFastRender
//
extern int corJsonFastRenderSize(CorNode* nodeP);

#endif  // CORJSON_RENDER_SIZE_H_
