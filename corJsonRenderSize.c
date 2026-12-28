//
// FILE            corJsonRenderSize.c - calculate size needed for JSON render of a CorNode tree
//
// AUTHOR          Ken Zangelin
//
// Copyright 2021 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <limits.h>                     // INT_MAX
#include <string.h>                     // strlen
#include <math.h>                       // fabs, isfinite

#include "corJson/CorJson.h"                // CorJson struct
#include "corJson/corJsonRenderSize.h"         // Own Interface



// -----------------------------------------------------------------------------
//
// countIntSize -
//
static int countIntSize(long long i)
{
  int                chars  = (i < 0)? 1 : 0;
  unsigned long long ui     = (i < 0)? 0ULL - (unsigned long long) i : (unsigned long long) i;  // NOT -i: LLONG_MIN has no positive long long

  while (ui > 9)  // NOT "> 10" - that stops one division early whenever ui divides down to exactly 10 (10, 100-109, 1000-1099, ...)
  {
    ui = ui / 10;
    ++chars;
  }

  return chars + 1;  // Adding an extra char - in case of rounding problems
}



// -----------------------------------------------------------------------------
//
// countFloatSize - an upper bound of corFloatTrim's length, without printing the number
//
// The size only allocates the buffer the render writes into, so a bound is as good as the length - and
// printing every float twice, here and again in the render, was 2 % of a query of entities with one
// GeoProperty Point each (perf, 2026-11-19). corFloatTrim writes, for a finite d:
//   |d| >= 1e21, or 0 < |d| < 5e-9:  %.17g at most - sign, 17 digits, '.', "e-308": 24
//   otherwise:                       %.9f at most, trimmed - sign, the integer digits, '.', nine decimals
//                                    (%.0f for a whole number: shorter)
// and "null" for inf/NaN. The extra char is kept: %.9f may round 9.9999999996 up to "10.000000000".
//
static int countFloatSize(double d)
{
  if (!isfinite(d))
    return 4;

  double a = fabs(d);

  if ((a >= 1e21) || ((a < 0.000000005) && (d != 0)))
    return 24 + 1;

  int intDigits = 1;
  while (a >= 10)
  {
    a /= 10;
    ++intDigits;
  }

  return 1 + intDigits + 1 + 9 + 1;
}



// -----------------------------------------------------------------------------
//
// corJsonEscapeLen - what each byte of a string takes rendered in JSON: 1, 2 for the escapes \" \\ \n \r \t \b \f,
// 6 for any other control character (\u00XX) - and 0 for the NUL that ends the string
//
const unsigned char corJsonEscapeLen[256] =
{
  0, 6, 6, 6, 6, 6, 6, 6, 2, 2, 2, 6, 2, 2, 6, 6,   // 0x00
  6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,   // 0x10
  1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x20
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x30
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x40
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1,   // 0x50
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x60
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x70
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x80
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x90
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0xa0
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0xb0
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0xc0
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0xd0
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0xe0
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1   // 0xf0
};



// -----------------------------------------------------------------------------
//
// escapedStringLen - like strlen but accounts for JSON escape expansion
//
static int escapedStringLen(const char* s)
{
  if (s == NULL)
    return 0;

  const unsigned char* sP  = (const unsigned char*) s;
  int                  len = 0;
  int                  cLen;

  while ((cLen = corJsonEscapeLen[*sP]) != 0)
  {
    len += cLen;
    ++sP;
  }

  return len;
}



// -----------------------------------------------------------------------------
//
// sizeAsInt - INT_MAX for a size that is no int
//
static int sizeAsInt(long long size)
{
  return (size > INT_MAX)? INT_MAX : (int) size;
}



// -----------------------------------------------------------------------------
//
// renderSize - an upper bound of what corJsonRender2 writes
//
// A container on one line is counted as if it had its lines. What it has more of is the space inside each bracket and
// after each comma: they are counted for every container and comma as soon as an option can put one on one line.
//
static void renderSize(CorJson* corJsonP, CorNode* nodeP, long long* accumulatedSizeP, int indentLevel, bool inVec)
{
  if (indentLevel > corJsonP->maxIndentLevel)
    indentLevel = corJsonP->maxIndentLevel;

  int indentLen = indentLevel * corJsonP->spacesPerIndent;
  int oneLine   = (corJsonP->arraysOnOneLine || corJsonP->shortArraysOnOneLine || corJsonP->objectsOnOneLine || corJsonP->shortObjectsOnOneLine)? 1 : 0;

  if (nodeP->type == CorObject)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1;

      if ((corJsonP->objectStartBracketOnNewLine == false) || (oneLine == 1))
        *accumulatedSizeP += strlen(corJsonP->stringAfterColon);
    }

    if (corJsonP->objectStartBracketOnNewLine == true)
      *accumulatedSizeP += 1 + indentLen;

    *accumulatedSizeP += 1;  // '{'

    if (nodeP->value.head != NULL)
    {
      *accumulatedSizeP += strlen(corJsonP->nlString);

      CorNode* nP = nodeP->value.head;

      while (nP != NULL)
      {
        renderSize(corJsonP, nP, accumulatedSizeP, indentLevel + 1, false);
        nP = nP->next;
      }
      *accumulatedSizeP += strlen(corJsonP->nlString);
      *accumulatedSizeP += indentLen;
    }

    *accumulatedSizeP += 1 + 2 * oneLine;  // '}'
  }
  else if (nodeP->type == CorArray)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1;

      if ((corJsonP->arrayStartBracketOnNewLine == false) || (oneLine == 1))
        *accumulatedSizeP += strlen(corJsonP->stringAfterColon);
    }

    if (corJsonP->arrayStartBracketOnNewLine == true)
    {
      *accumulatedSizeP += 1;  // "\n"
      *accumulatedSizeP += indentLen;
    }

    *accumulatedSizeP += 1;  // '['

    if (nodeP->value.head != NULL)
    {
      *accumulatedSizeP += strlen(corJsonP->nlString);

      CorNode* nP      = nodeP->value.head;

      while (nP != NULL)
      {
        renderSize(corJsonP, nP, accumulatedSizeP, indentLevel + 1, true);
        nP = nP->next;
      }

      *accumulatedSizeP += strlen(corJsonP->nlString);
      *accumulatedSizeP += indentLen;
    }

    *accumulatedSizeP += 1 + 2 * oneLine;  // ']'
  }
  else if (nodeP->type == CorString)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1 + strlen(corJsonP->stringAfterColon);
    }

    *accumulatedSizeP += (nodeP->value.s != NULL)? 1 + escapedStringLen(nodeP->value.s) + 1 : 4;  // no string: null
  }
  else if (nodeP->type == CorInt)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1 + strlen(corJsonP->stringAfterColon);
    }

      *accumulatedSizeP += countIntSize(nodeP->value.i);
  }
  else if (nodeP->type == CorFloat)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1 + strlen(corJsonP->stringAfterColon);
    }

      *accumulatedSizeP += countFloatSize(nodeP->value.f);
  }
  else if (nodeP->type == CorBoolean)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1 + strlen(corJsonP->stringAfterColon);
    }

    *accumulatedSizeP += (nodeP->value.b == true)? 4 : 5;
  }
  else if (nodeP->type == CorNull)
  {
    *accumulatedSizeP += indentLen;

    if (inVec == false)
    {
      *accumulatedSizeP += 1 + escapedStringLen(nodeP->name) + 1;
      *accumulatedSizeP += strlen(corJsonP->stringBeforeColon) + 1 + strlen(corJsonP->stringAfterColon);
    }

    *accumulatedSizeP += 4;  // null
  }

  if (nodeP->next != NULL)
  {
    *accumulatedSizeP += 1;  // ','
    if ((corJsonP->spaceAfterComma == true) || (oneLine == 1))
      *accumulatedSizeP += 1;  // ' '

    *accumulatedSizeP += strlen(corJsonP->nlString);
  }
}



extern void corJsonIndentLevelInit(CorJson* corJsonP);  // From corJsonRender.c
// -----------------------------------------------------------------------------
//
// corJsonRenderSize - calculate size needed for JSON render of a CorNode
//
int corJsonRenderSize(CorJson* corJsonP, CorNode* nodeP)
{
  long long accumulatedSize = 3;  // Adding 3 bytes as "extra"

  if (corJsonP->spacesPerIndent != 0)
    corJsonIndentLevelInit(corJsonP);

  if ((nodeP->type != CorObject) && (nodeP->type != CorArray))
  {
    renderSize(corJsonP, nodeP, &accumulatedSize, 0, true);
    return sizeAsInt(accumulatedSize);
  }

  CorNode* childP = nodeP->value.head;
  bool   isVec  = (nodeP->type == CorArray)? true : false;

  ++accumulatedSize;  // Either '{' or '['

  // If children, a newline is appended after the initial '[' or '{'
  if (nodeP->value.head != NULL)
    accumulatedSize += strlen(corJsonP->nlString);

  while (childP != NULL)
  {
    renderSize(corJsonP, childP, &accumulatedSize, 1, isVec);
    childP = childP->next;
  }

  // If children, a newline is appended before the last ']' or '}'
  if (nodeP->value.head != NULL)
    accumulatedSize += strlen(corJsonP->nlString);

  ++accumulatedSize;  // Either '}' or ']'

  // A last newline is appended at the end
  accumulatedSize += strlen(corJsonP->nlString);

  return sizeAsInt(accumulatedSize + accumulatedSize / 20);  // Adding 5% for security
}



// -----------------------------------------------------------------------------
//
// fastRenderSize -
//
static void fastRenderSize(long long* accumulatedSizeP, CorNode* nodeP, bool inVec)
{
  if (inVec == false)
    *accumulatedSizeP += escapedStringLen(nodeP->name) + 3; // "NAME":

  if (nodeP->type == CorObject)
  {
    *accumulatedSizeP += 2;  // '{' + '}'

    CorNode* nP = nodeP->value.head;
    while (nP != NULL)
    {
      fastRenderSize(accumulatedSizeP, nP, false);
      nP = nP->next;
    }
  }
  else if (nodeP->type == CorArray)
  {
    *accumulatedSizeP += 2;  // '[' + ']'

    CorNode* nP = nodeP->value.head;
    while (nP != NULL)
    {
      fastRenderSize(accumulatedSizeP, nP, true);
      nP = nP->next;
    }
  }
  else if (nodeP->type == CorString)   *accumulatedSizeP += (nodeP->value.s != NULL)? escapedStringLen(nodeP->value.s) + 2 : 4;  // "VALUE" or null
  else if (nodeP->type == CorInt)      *accumulatedSizeP += countIntSize(nodeP->value.i);
  else if (nodeP->type == CorFloat)    *accumulatedSizeP += countFloatSize(nodeP->value.f);
  else if (nodeP->type == CorBoolean)  *accumulatedSizeP += (nodeP->value.b == true)? 4 : 5;
  else if (nodeP->type == CorNull)     *accumulatedSizeP += 4;

  if (nodeP->next != NULL)
    *accumulatedSizeP += 1;  // ','
}



// -----------------------------------------------------------------------------
//
// corJsonFastRenderSize -
//
int corJsonFastRenderSize(CorNode* nodeP)
{
  long long accumulatedSize = 3;  // Adding 3 bytes as "extra"

  if ((nodeP->type != CorObject) && (nodeP->type != CorArray))
  {
    fastRenderSize(&accumulatedSize, nodeP, true);
    return sizeAsInt(accumulatedSize);
  }

  CorNode* childP = nodeP->value.head;
  bool   isVec  = (nodeP->type == CorArray)? true : false;

  accumulatedSize += 2;  // '{' or '['  +  '}' or ']'

  while (childP != NULL)
  {
    fastRenderSize(&accumulatedSize, childP, isVec);
    childP = childP->next;
  }

  return sizeAsInt(accumulatedSize + accumulatedSize / 20);  // Adding 5% for security
}
