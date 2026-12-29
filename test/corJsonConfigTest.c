//
// FILE            corJsonConfigTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // MAP_ANONYMOUS, mkdtemp, locale_t
#endif
#include "testJson.h"                   // testParse, testPretty
#if defined(__linux__)
#include "mocks.h"                      // mallocMock, callocMock
#endif
#include "corJson/corJsonConfig.h"      // corJsonConfig



static const char* text = "{\"a\":1,\"b\":[2,{\"c\":\"x\"}],\"d\":{}}";

static const char* rendered(CorJsonConfigItem item, char* value)
{
  testInit();
  COR_CHECK_INT(corJsonConfig(&testJson, item, value), CorJsonOk);
  return testPretty(testParseMore(text));
}

COR_TEST(theDefault)
{
  const char* expected = "{\n  \"a\": 1,\n  \"b\": [\n    2,\n    {\n      \"c\": \"x\"\n    }\n  ],\n  \"d\": {}\n}\n";

  COR_CHECK_STR(testPretty(testParse(text)), expected);
  COR_CHECK_STR(rendered(CorJsonConfigDefault, NULL), expected);
}

COR_TEST(defaultAfterMinimized)
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigMinimized, NULL);
  COR_CHECK_STR(testPretty(testParseMore("{\"a\":1}")), "{\"a\":1}");
  corJsonConfig(&testJson, CorJsonConfigDefault, NULL);
  COR_CHECK_STR(testPretty(testParseMore("{\"a\":1}")), "{\n  \"a\": 1\n}\n");
}

COR_TEST(theIndentation)
{
  COR_CHECK_STR(rendered(CorJsonConfigIndentStep, "0"), "{\n\"a\": 1,\n\"b\": [\n2,\n{\n\"c\": \"x\"\n}\n],\n\"d\": {}\n}\n");
  COR_CHECK_STR(rendered(CorJsonConfigIndentStep, "1"), "{\n \"a\": 1,\n \"b\": [\n  2,\n  {\n   \"c\": \"x\"\n  }\n ],\n \"d\": {}\n}\n");

  testInit();
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigIndentStep, NULL), CorJsonBadParam);
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigIndentStep, ""), CorJsonBadParam);
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigIndentStep, "-1"), CorJsonBadParam);
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigIndentStep, "9999999999"), CorJsonBadParam);
  COR_CHECK_INT(testJson.spacesPerIndent, 2);

  testPretty(testParseMore("[1]"));              // the indentation strings are made
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigIndentStep, "4"), CorJsonAlreadyConfigured);
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[\n  1\n]\n");
}

COR_TEST(theNewline)
{
  const char* noNewline = "{  \"a\": 1,  \"b\": [    2,    {      \"c\": \"x\"    }  ],  \"d\": {}}";
  char        custom[]  = "\r\n";

  COR_CHECK_STR(rendered(CorJsonConfigNewlineString, NULL), noNewline);
  COR_CHECK_STR(rendered(CorJsonConfigNewlineString, ""), noNewline);

  testInit();
  corJsonConfig(&testJson, CorJsonConfigNewlineString, " ");
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[   1 ] ");
  corJsonConfig(&testJson, CorJsonConfigNewlineString, "\n");
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[\n  1\n]\n");
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigNewlineString, " \n"), CorJsonOk);
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigNewlineString, "\n\n"), CorJsonOk);
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigNewlineString, custom), CorJsonOk);
  custom[0] = 'x';                               // a copy is kept
  COR_CHECK_STR(testPretty(testParseMore("[1]")), "[\r\n  1\r\n]\r\n");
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

COR_TEST(aNewlineStringWithoutMemory)
{
  testInit();
  testAlloc.bytesLeft = 0;
  mallocMock = noMalloc;
  callocMock = noCalloc;
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigNewlineString, "\r\n"), CorJsonAllocError);
  COR_CHECK_STR(testJson.nlString, "");
}
#endif


COR_TEST(theColon)
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigSpaceBeforeColon, NULL);
  COR_CHECK_STR(testPretty(testParseMore("{\"a\":1}")), "{\n  \"a\" : 1\n}\n");
  corJsonConfig(&testJson, CorJsonConfigNoSpaceAfterColon, NULL);
  COR_CHECK_STR(testPretty(testParseMore("{\"a\":1}")), "{\n  \"a\" :1\n}\n");
}

COR_TEST(theBrackets)
{
  COR_CHECK_STR(rendered(CorJsonConfigObjectStartOnNewLine, NULL),
                "{\n  \"a\": 1,\n  \"b\": [\n    2,\n    \n    {\n      \"c\": \"x\"\n    }\n  ],\n  \"d\":\n  {}\n}\n");
  COR_CHECK_STR(rendered(CorJsonConfigArrayStartOnNewLine, NULL),
                "{\n  \"a\": 1,\n  \"b\":\n  [\n    2,\n    {\n      \"c\": \"x\"\n    }\n  ],\n  \"d\": {}\n}\n");
}

COR_TEST(onOneLine)
{
  COR_CHECK_STR(rendered(CorJsonConfigObjectsOnOneLine, NULL),      "{\n  \"a\": 1,\n  \"b\": [\n    2,\n    { \"c\": \"x\" }\n  ],\n  \"d\": {  }\n}\n");
  COR_CHECK_STR(rendered(CorJsonConfigShortObjectsOnOneLine, NULL), "{\n  \"a\": 1,\n  \"b\": [\n    2,\n    { \"c\": \"x\" }\n  ],\n  \"d\": {  }\n}\n");
  COR_CHECK_STR(rendered(CorJsonConfigShortArraysOnOneLine, NULL),   // an array with a container in it is not short
                "{\n  \"a\": 1,\n  \"b\": [\n    2,\n    {\n      \"c\": \"x\"\n    }\n  ],\n  \"d\": {}\n}\n");
}

COR_TEST(arraysOnOneLine)
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigArraysOnOneLine, NULL);
  COR_CHECK_STR(testPretty(testParseMore("{\"a\":[1,\"x\"],\"b\":[],\"c\":{}}")), "{\n  \"a\": [ 1, \"x\" ],\n  \"b\": [  ],\n  \"c\": {}\n}\n");
}

COR_TEST(theLengthOfAShortContainer)
{
  testInit();
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigShortArrayMaxLen,  "17"), CorJsonOk);
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigShortObjectMaxLen, "18"), CorJsonOk);
  COR_CHECK_INT(testJson.shortArrayMaxLen,  17);
  COR_CHECK_INT(testJson.shortObjectMaxLen, 18);

  char* defaults[] = { NULL, "", "2", "-5", "x" };
  for (int ix = 0; ix < 5; ix++)
  {
    testJson.shortArrayMaxLen  = 1;
    testJson.shortObjectMaxLen = 1;
    corJsonConfig(&testJson, CorJsonConfigShortArrayMaxLen,  defaults[ix]);
    corJsonConfig(&testJson, CorJsonConfigShortObjectMaxLen, defaults[ix]);
    COR_CHECK_INT(testJson.shortArrayMaxLen,  80);
    COR_CHECK_INT(testJson.shortObjectMaxLen, 80);
  }

  corJsonConfig(&testJson, CorJsonConfigShortArrayMaxLen, "3");
  COR_CHECK_INT(testJson.shortArrayMaxLen, 3);
}
