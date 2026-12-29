//
// FILE            corJsonRenderTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // MAP_ANONYMOUS, mkdtemp, locale_t
#endif
#include <float.h>                      // DBL_MAX
#include <limits.h>                     // LLONG_MIN
#include <math.h>                       // INFINITY

#include "corTree/corTreeBuilder.h"     // corTree*

#include "testJson.h"                   // testFast, testPretty
#if defined(__linux__)
#include "mocks.h"                      // mallocMock, callocMock
#endif
#include "corJson/corJsonConfig.h"      // corJsonConfig



static CorNode* everyType(void)
{
  CorNode* treeP = corTreeObject(&testAlloc, NULL);
  CorNode* arrayP = corTreeArray(&testAlloc, "a");

  corTreeChildAdd(arrayP, corTreeString(&testAlloc, NULL, "x"));
  corTreeChildAdd(arrayP, corTreeInteger(&testAlloc, NULL, LLONG_MIN));
  corTreeChildAdd(arrayP, corTreeFloat(&testAlloc, NULL, 2.5));
  corTreeChildAdd(arrayP, corTreeBoolean(&testAlloc, NULL, true));
  corTreeChildAdd(arrayP, corTreeNull(&testAlloc, NULL));
  corTreeChildAdd(arrayP, corTreeObject(&testAlloc, NULL));
  corTreeChildAdd(treeP, arrayP);
  corTreeChildAdd(treeP, corTreeString(&testAlloc, "s", ""));
  corTreeChildAdd(treeP, corTreeInteger(&testAlloc, "i", LLONG_MAX));
  corTreeChildAdd(treeP, corTreeFloat(&testAlloc, "f", -0.125));
  corTreeChildAdd(treeP, corTreeBoolean(&testAlloc, "b", false));
  corTreeChildAdd(treeP, corTreeNull(&testAlloc, "n"));
  return treeP;
}

COR_TEST(everyTypeCompact)
{
  testInit();
  COR_CHECK_STR(testFast(everyType()),
                "{\"a\":[\"x\",-9223372036854775808,2.5,true,null,{}],\"s\":\"\",\"i\":9223372036854775807,\"f\":-0.125,\"b\":false,\"n\":null}");
}

COR_TEST(everyTypePretty)
{
  testInit();
  COR_CHECK_STR(testPretty(everyType()),
                "{\n  \"a\": [\n    \"x\",\n    -9223372036854775808,\n    2.5,\n    true,\n    null,\n    {}\n  ],\n  \"s\": \"\",\n"
                "  \"i\": 9223372036854775807,\n  \"f\": -0.125,\n  \"b\": false,\n  \"n\": null\n}\n");
}

COR_TEST(aStringThatIsNullIsNull)
{
  CorNode* treeP;

  testInit();
  treeP = corTreeObject(&testAlloc, NULL);
  corTreeChildAdd(treeP, corTreeString(&testAlloc, "a", NULL));
  corTreeChildAdd(treeP, corTreeString(&testAlloc, "b", ""));
  COR_CHECK_STR(testFast(treeP), "{\"a\":null,\"b\":\"\"}");
  COR_CHECK_STR(testPretty(treeP), "{\n  \"a\": null,\n  \"b\": \"\"\n}\n");
  COR_CHECK_STR(testFast(treeP->value.head), "null");
  COR_CHECK_STR(testPretty(treeP->value.head), "null");

  CorNode* outerP = corTreeArray(&testAlloc, NULL);
  corTreeChildAdd(outerP, treeP);
  corJsonConfig(&testJson, CorJsonConfigShortObjectsOnOneLine, NULL);
  COR_CHECK_STR(testPretty(outerP), "[\n  { \"a\": null, \"b\": \"\" }\n]\n");
}

COR_TEST(aMemberWithoutAName)
{
  CorNode* treeP;

  testInit();
  treeP = corTreeObject(&testAlloc, NULL);
  corTreeChildAdd(treeP, corTreeInteger(&testAlloc, NULL, 1));
  COR_CHECK_STR(testFast(treeP), "{\"\":1}");

  CorNode* outerP = corTreeArray(&testAlloc, NULL);
  corTreeChildAdd(outerP, treeP);
  corJsonConfig(&testJson, CorJsonConfigShortObjectsOnOneLine, NULL);
  COR_CHECK_STR(testPretty(outerP), "[\n  { \"\": 1 }\n]\n");
}

COR_TEST(everyByteOfAString)                     // and of a name: escaped as RFC 8259 § 7 says, and back
{
  char value[300];
  char expected[2048] = "{\"";

  for (int c = 1; c < 256; c++)
  {
    char* p = &expected[strlen(expected)];

    value[c - 1] = (char) c;
    if      (c == '"')   strcpy(p, "\\\"");
    else if (c == '\\')  strcpy(p, "\\\\");
    else if (c == '\n')  strcpy(p, "\\n");
    else if (c == '\r')  strcpy(p, "\\r");
    else if (c == '\t')  strcpy(p, "\\t");
    else if (c == '\b')  strcpy(p, "\\b");
    else if (c == '\f')  strcpy(p, "\\f");
    else if (c < 0x20)   snprintf(p, 8, "\\u%04x", c);
    else                 snprintf(p, 8, "%c", c);
  }
  value[255] = 0;
  strcat(expected, "\":1}");

  testInit();
  CorNode* treeP = corTreeObject(&testAlloc, NULL);
  corTreeChildAdd(treeP, corTreeInteger(&testAlloc, value, 1));
  COR_CHECK_STR(testFast(treeP), expected);
  COR_CHECK_STR(testParse(expected)->value.head->name, value);
}

COR_TEST(aScalarOnItsOwn)
{
  CorNode* treeP = testParse("[1,\"x\",2.5,null,true]");

  COR_CHECK_STR(testFast(treeP->value.head), "1");
  COR_CHECK_STR(testPretty(treeP->value.head), "1");
  COR_CHECK_STR(testFast(treeP->value.head->next), "\"x\"");
  COR_CHECK_STR(testFast(treeP->value.head->next->next), "2.5");
  COR_CHECK_STR(testPretty(treeP->value.tail), "true");
  COR_CHECK_STR(testFast(treeP), "[1,\"x\",2.5,null,true]");
}

COR_TEST(theTreeIsOnlyRead)                      // threads can render one tree at the same time
{
  size_t   page   = sysconf(_SC_PAGESIZE);
  CorNode* nodeV  = mmap(NULL, page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

  testInit();
  nodeV[0].type       = CorArray;
  nodeV[0].value.head = &nodeV[1];
  nodeV[0].value.tail = &nodeV[2];
  nodeV[1].type       = CorInt;
  nodeV[1].value.i    = 1;
  nodeV[1].next       = &nodeV[2];
  nodeV[2].type       = CorNull;
  COR_CHECK_INT(mprotect(nodeV, page, PROT_READ), 0);

  COR_CHECK_STR(testFast(nodeV), "[1,null]");
  COR_CHECK_STR(testPretty(nodeV), "[\n  1,\n  null\n]\n");
  COR_CHECK_STR(testFast(&nodeV[1]), "1");
  COR_CHECK_STR(testPretty(&nodeV[1]), "1");
  munmap(nodeV, page);
}



// -----------------------------------------------------------------------------
//
// Numbers
//
static bool readsBack(double d)
{
  CorNode node = { .type = CorFloat, .value.f = d };
  char    text[64];

  testInit();
  snprintf(text, sizeof(text), "%s", testFast(&node));

  CorNode* backP = testParseMore(text);
  if (backP == NULL)
    return false;
  return ((backP->type == CorInt) ? (double) backP->value.i : backP->value.f) == d;
}

COR_TEST(floatsReadBackTheSame)                  // up to 9 decimals, all of them from 1e21 up and below 5e-9
{
  unsigned long long seed = 88172645463325252ULL;

  for (int ix = 0; ix < 20000; ix++)
  {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;

    double decimals = (double) (seed >> 12) / 1e9;                        // 9 decimals, up to 4503599
    double huge     = ldexp((double) (seed >> 11), 18 + (int) (seed % 950));
    double tiny     = ldexp((double) (seed >> 11), -82 - (int) (seed % 960));
    double whole    = (double) (seed >> (seed % 60));

    COR_CHECK(readsBack(decimals));
    COR_CHECK(readsBack(-decimals));
    COR_CHECK(readsBack(huge));
    COR_CHECK(readsBack(tiny));
    COR_CHECK(readsBack(whole));
  }

  COR_CHECK(readsBack(DBL_MAX));
  COR_CHECK(readsBack(DBL_MIN));
  COR_CHECK(readsBack(4.9e-324));
  COR_CHECK(readsBack(1e21));
}

COR_TEST(floatsThatAreRounded)
{
  COR_CHECK_STR(testRoundTrip("0.1234567891234"), "0.123456789");
  COR_CHECK_STR(testRoundTrip("9.9999999996"), "10");
  COR_CHECK_STR(testRoundTrip("1.50"), "1.5");
  COR_CHECK_STR(testRoundTrip("1.0"), "1");
  COR_CHECK_STR(testRoundTrip("1e-12"), "1e-12");
  COR_CHECK_STR(testRoundTrip("1.5e300"), "1.5e+300");
}

COR_TEST(floatsThatAreNotFinite)
{
  CorNode node = { .type = CorFloat, .value.f = INFINITY };

  testInit();
  COR_CHECK_STR(testFast(&node), "null");
  node.value.f = NAN;
  COR_CHECK_STR(testPretty(&node), "null");
}

COR_TEST(integersReadBackTheSame)
{
  static const long long limits[] = { 0, 1, -1, 9, 10, -10, 99, 100, 109, 999, 1000, 1099, LLONG_MAX, LLONG_MIN };

  for (size_t ix = 0; ix < sizeof(limits) / sizeof(limits[0]); ix++)
  {
    CorNode node = { .type = CorInt, .value.i = limits[ix] };

    testInit();
    COR_CHECK_INT(testParseMore(testFast(&node))->value.i, limits[ix]);
  }
}



// -----------------------------------------------------------------------------
//
// Layout
//
COR_TEST(containersInAContainerOnOneLine)
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigArraysOnOneLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigObjectsOnOneLine, NULL);
  COR_CHECK_STR(testPretty(testParseMore("[[1,[2,3],4,{\"a\":5,\"b\":6},7,8],9]")),
                "[\n  [ 1, [ 2, 3 ], 4, { \"a\": 5, \"b\": 6 }, 7, 8 ],\n  9\n]\n");
  COR_CHECK(testJson.spaceAfterComma == false);
}

COR_TEST(shortArrays)
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigShortArraysOnOneLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigShortArrayMaxLen, "10");
  COR_CHECK_STR(testPretty(testParseMore("{\"a\":[1,2,3,45],\"b\":[1,2,3,456]}")),
                "{\n  \"a\": [ 1, 2, 3, 45 ],\n  \"b\": [\n    1,\n    2,\n    3,\n    456\n  ]\n}\n");
  COR_CHECK_STR(testPretty(testParseMore("[[true,1.5],[false,1.5],[null,\"abc\"],[null,\"abcd\"]]")),
                "[\n  [ true, 1.5 ],\n  [\n    false,\n    1.5\n  ],\n  [ null, \"abc\" ],\n  [\n    null,\n    \"abcd\"\n  ]\n]\n");
}

COR_TEST(anArrayOfManyContainersIsNotShort)
{
  CorNode* treeP;

  testInit();
  treeP = corTreeArray(&testAlloc, NULL);
  CorNode* innerP = corTreeArray(&testAlloc, NULL);
  corTreeChildAdd(treeP, innerP);

  int      nodes = 220000;                       // counting 10000 for each of them passes INT_MAX
  CorNode* nodeV = calloc(nodes, sizeof(CorNode));

  for (int ix = 0; ix < nodes; ix++)
  {
    nodeV[ix].type = CorArray;
    nodeV[ix].next = (ix < nodes - 1) ? &nodeV[ix + 1] : NULL;
  }
  innerP->value.head = nodeV;
  innerP->value.tail = &nodeV[nodes - 1];

  corJsonConfig(&testJson, CorJsonConfigShortArraysOnOneLine, NULL);
  COR_CHECK_INT(strncmp(testPretty(treeP), "[\n  [\n    [  ],\n    [  ],\n", 26), 0);
  free(nodeV);
}

COR_TEST(deeperThanTheIndentation)               // 50 levels of indentation - the deeper ones share the last
{
  char text[256];

  memset(text, '[', 60);
  memset(&text[60], ']', 60);
  text[120] = 0;
  testInit();

  const char* s = testPretty(testParseMore(text));
  const char* p = strstr(s, "[]");
  int         spaces = 0;

  while (p[-1 - spaces] == ' ')
    ++spaces;
  COR_CHECK_INT(spaces, 49 * 2);
  COR_CHECK_STR(testRoundTrip(s), text);
}

COR_TEST(theIndentationSetInTheStruct)           // as corRest does: spacesPerIndent, without corJsonConfig
{
  testInit();
  testJson.spacesPerIndent = 4;
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[\n    1\n]\n");
  testJson.spacesPerIndent = 1;                  // after a render
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[\n 1\n]\n");
  testJson.spacesPerIndent = 8;
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[\n        1\n]\n");
}

COR_TEST(anIndentationThatIsNone)                // rendered without
{
  static const int spacesV[] = { -1, -100, INT_MIN, INT_MAX, 2000000000, 3506100 };

  for (size_t ix = 0; ix < sizeof(spacesV) / sizeof(spacesV[0]); ix++)
  {
    testInit();
    testJson.spacesPerIndent = spacesV[ix];
    COR_CHECK_STR(testPretty(testParseMore("[1,[2]]")), "[\n1,\n[\n2\n]\n]\n");
  }
}

#if defined(__linux__)
static void* noMalloc(size_t size)
{
  (void) size;
  return NULL;
}

static void* noCalloc(size_t n, size_t size)
{
  (void) n;
  (void) size;
  return NULL;
}

COR_TEST(noMemoryForTheIndentation)
{
  CorNode* treeP = testParse("[1,2]");

  testAlloc.bytesLeft = 0;
  mallocMock = noMalloc;
  callocMock = noCalloc;
  COR_CHECK_STR(testPretty(treeP), "[\n1,\n2\n]\n");
}
#endif
