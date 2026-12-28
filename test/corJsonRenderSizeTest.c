//
// FILE            corJsonRenderSizeTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // MAP_ANONYMOUS, mkdtemp, locale_t
#endif
#include <limits.h>                     // INT_MAX

#include "corTree/corTreeBuilder.h"     // corTree*

#include "testJson.h"                   // testFast, testPretty

#include "corJson/corJsonConfig.h"      // corJsonConfig



// -----------------------------------------------------------------------------
//
// repeated - a container with the same item many times: a byte too few in the size of one of them adds up, past the bytes extra
//
static const char* repeated(char open, const char* item, char close)
{
  static char text[8192];
  int         len = 0;

  text[len++] = open;
  for (int ix = 0; ix < 60; ix++)
    len += snprintf(&text[len], sizeof(text) - len, "%s%s", (ix > 0) ? "," : "", item);
  text[len++] = close;
  text[len]   = 0;
  return text;
}

static const char* objectMembers[] =
{
  "\"a\":{}", "\"a\":[]", "\"\":{}", "\"a\":1", "\"a\":-1.5", "\"a\":\"\"", "\"a\":true", "\"a\":false", "\"a\":null", "\"\\u0001\":\"\\n\"",
  "\"a\":[[1,2,3]]", "\"a\":{\"b\":{}}"
};

static const char* arrayItems[] = { "{}", "[]", "1", "-1.5", "\"\"", "true", "false", "null", "\"\\u0001\"", "[1,2,3]", "[[],[]]", "{\"b\":[{},{}]}" };

COR_TEST(compactFits)
{
  for (int ix = 0; ix < 12; ix++)
  {
    const char* text = repeated('{', objectMembers[ix], '}');
    COR_CHECK_STR(testRoundTrip(text), text);
    text = repeated('[', arrayItems[ix], ']');
    COR_CHECK_STR(testRoundTrip(text), text);
  }
}

static void everyLayout(const char* text)
{
  static char* newlines[] = { "\n", "", "\r\n" };
  static char* steps[]    = { "0", "1", "3" };

  for (int layout = 0; layout < 3 * 3 * 256; layout++)
  {
    int bits = layout / 9;

    testInit();
    corJsonConfig(&testJson, CorJsonConfigNewlineString, newlines[layout % 3]);
    corJsonConfig(&testJson, CorJsonConfigIndentStep, steps[(layout / 3) % 3]);
    if (bits & 0x01)  corJsonConfig(&testJson, CorJsonConfigSpaceBeforeColon, NULL);
    if (bits & 0x02)  corJsonConfig(&testJson, CorJsonConfigNoSpaceAfterColon, NULL);
    if (bits & 0x04)  corJsonConfig(&testJson, CorJsonConfigObjectStartOnNewLine, NULL);
    if (bits & 0x08)  corJsonConfig(&testJson, CorJsonConfigArrayStartOnNewLine, NULL);
    if (bits & 0x10)  corJsonConfig(&testJson, CorJsonConfigArraysOnOneLine, NULL);
    if (bits & 0x20)  corJsonConfig(&testJson, CorJsonConfigShortArraysOnOneLine, NULL);
    if (bits & 0x40)  corJsonConfig(&testJson, CorJsonConfigObjectsOnOneLine, NULL);
    if (bits & 0x80)  corJsonConfig(&testJson, CorJsonConfigShortObjectsOnOneLine, NULL);

    CorNode*    treeP = testParseMore(text);
    int         size  = corJsonRenderSize(&testJson, treeP);
    const char* s     = testPretty(treeP);

    if ((int) strlen(s) >= size)
    {
      char what[128];

      snprintf(what, sizeof(what), "layout %d: %d bytes in %d for %.40s", layout, (int) strlen(s), size, text);
      COR_CHECK_STR(what, "");
      return;
    }
    COR_CHECK_STR(testFast(testParseMore(s)), text);
  }
}

COR_TEST(objectsFitInEveryLayout)
{
  for (int ix = 0; ix < 5; ix++)
    everyLayout(repeated('{', objectMembers[ix], '}'));
}

COR_TEST(moreObjectsFitInEveryLayout)
{
  for (int ix = 5; ix < 12; ix++)
    everyLayout(repeated('{', objectMembers[ix], '}'));
}

COR_TEST(arraysFitInEveryLayout)
{
  for (int ix = 0; ix < 6; ix++)
    everyLayout(repeated('[', arrayItems[ix], ']'));
}

COR_TEST(moreArraysFitInEveryLayout)
{
  for (int ix = 6; ix < 12; ix++)
    everyLayout(repeated('[', arrayItems[ix], ']'));
}

COR_TEST(scalarsFit)
{
  static const char* scalars[] = { "0", "-1", "\"\"", "\"a\\u0001\"", "true", "false", "null", "-0.123456789", "1e+300", "123456789012345683968" };

  for (int ix = 0; ix < 10; ix++)
  {
    CorNode* treeP = testParse(scalars[ix]);

    COR_CHECK_STR(testPretty(treeP), scalars[ix]);
    COR_CHECK_STR(testFast(treeP), scalars[ix]);
  }
}

COR_TEST(everyFloatFits)
{
  unsigned long long seed = 88172645463325252ULL;

  testInit();
  for (int ix = 0; ix < 100000; ix++)
  {
    CorNode node = { .type = CorFloat };

    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    memcpy(&node.value.f, &seed, sizeof(double));                            // any exponent
    testFast(&node);
    node.value.f = (double) (long long) seed / (double) (1ULL << (ix % 64));   // the usual ones
    testFast(&node);
  }
}



// -----------------------------------------------------------------------------
//
// Sizes past INT_MAX: INT_MAX is returned
//
// The trees are small: the 1000 children of each of 1000 nodes are the same 1000 nodes
//
static CorNode leaves[1000];
static CorNode branches[1000];
static CorNode root;

static CorNode* millionNodes(char* s)
{
  for (int ix = 0; ix < 1000; ix++)
  {
    leaves[ix].type         = CorString;
    leaves[ix].value.s      = s;
    leaves[ix].next         = (ix < 999) ? &leaves[ix + 1] : NULL;
    branches[ix].type       = CorArray;
    branches[ix].value.head = &leaves[0];
    branches[ix].value.tail = &leaves[999];
    branches[ix].next       = (ix < 999) ? &branches[ix + 1] : NULL;
  }
  root.type       = CorArray;
  root.value.head = &branches[0];
  root.value.tail = &branches[999];
  return &root;
}

COR_TEST(aPrettySizePastIntMax)
{
  testInit();
  testJson.spacesPerIndent = 1000;
  COR_CHECK_INT(corJsonRenderSize(&testJson, millionNodes("")), 2106304206);
  testJson.spacesPerIndent = 1100;               // 2.2e9
  COR_CHECK_INT(corJsonRenderSize(&testJson, millionNodes("")), INT_MAX);
  testJson.spacesPerIndent = 2200;               // 4.4e9
  COR_CHECK_INT(corJsonRenderSize(&testJson, millionNodes("")), INT_MAX);
}

COR_TEST(aCompactSizePastIntMax)
{
  static char controls[1001];
  const char* preload = getenv("LD_PRELOAD");

  COR_CHECK_INT(corJsonFastRenderSize(millionNodes("")), 3152104);           // 1000 * (2 + 1000 * 3 - 1 + 1) - 1 + 5, and the 5 %

  if ((preload != NULL) && (strstr(preload, "valgrind") != NULL))
    return;                                      // 1e9 bytes read: too slow there

  memset(controls, 1, 350);                      // 2100 bytes rendered, with the 5 % extra 2.2e9 in all
  COR_CHECK_INT(corJsonFastRenderSize(millionNodes(controls)), INT_MAX);
  memset(controls, 1, 750);                      // 4.5e9
  COR_CHECK_INT(corJsonFastRenderSize(millionNodes(controls)), INT_MAX);
}
