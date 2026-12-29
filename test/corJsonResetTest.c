//
// FILE            corJsonResetTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // MAP_ANONYMOUS, mkdtemp, locale_t
#endif
#include "testJson.h"                   // testParse

#include "corJson/corJsonConfig.h"      // corJsonConfig
#include "corJson/corJsonReset.h"       // corJsonReset



static bool anyKey(CorJson* corJsonP, CorNode* containerP, CorNode* nodeP, int depth)
{
  (void) corJsonP;
  (void) containerP;
  (void) nodeP;
  (void) depth;
  return true;
}

COR_TEST(asNew)                                  // everything a parse or corJsonConfig sets is as corJsonCreate leaves it
{
  CorJson fresh;

  testInit();
  fresh = testJson;

  corJsonConfig(&testJson, CorJsonConfigIndentStep, "3");
  corJsonConfig(&testJson, CorJsonConfigNewlineString, " ");
  corJsonConfig(&testJson, CorJsonConfigSpaceBeforeColon, NULL);
  corJsonConfig(&testJson, CorJsonConfigNoSpaceAfterColon, NULL);
  corJsonConfig(&testJson, CorJsonConfigObjectStartOnNewLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigArrayStartOnNewLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigArraysOnOneLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigShortArraysOnOneLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigObjectsOnOneLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigShortObjectsOnOneLine, NULL);
  corJsonConfig(&testJson, CorJsonConfigShortArrayMaxLen, "17");
  corJsonConfig(&testJson, CorJsonConfigShortObjectMaxLen, "17");
  corJsonConfig(&testJson, CorJsonConfigSorted, NULL);
  testJson.keyF     = anyKey;
  testJson.keyDataP = &fresh;
  testPretty(testParseMore("[1]"));
  testParseMore("[\n[\nx");
  COR_CHECK_INT(testJson.lineNo, 3);

  COR_CHECK_INT(corJsonReset(&testJson), CorJsonOk);
  COR_CHECK(testJson.kallocP == &testAlloc);
  COR_CHECK_INT(testJson.lineNo, 1);
  COR_CHECK_STR(testJson.errorString, "");
  memset(testJson.errorString, 0, sizeof(testJson.errorString));       // the bytes after the NUL
  COR_CHECK_INT(memcmp(&testJson, &fresh, sizeof(CorJson)), 0);
}
