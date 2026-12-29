//
// FILE            corJsonCreateTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // MAP_ANONYMOUS, mkdtemp, locale_t
#endif
#include "testJson.h"                   // testAlloc
#if defined(__linux__)
#include "mocks.h"                      // mallocMock, callocMock
#endif



COR_TEST(theDefaults)
{
  CorJson  corJson;
  CorAlloc alloc;
  char     buf[256];

  corAllocBufferInit(&alloc, buf, sizeof(buf), 1024, NULL, "test");
  memset(&corJson, 0xFF, sizeof(corJson));

  COR_CHECK(corJsonCreate(&corJson, &alloc) == &corJson);
  COR_CHECK(corJson.kallocP == &alloc);
  COR_CHECK(corJson.tree == NULL);
  COR_CHECK(corJson.keyF == NULL);
  COR_CHECK_INT(corJson.status, CorJsonOk);
  COR_CHECK_INT(corJson.lineNo, 1);
  COR_CHECK_STR(corJson.errorString, "");
  COR_CHECK_INT(corJson.spacesPerIndent, 2);
  COR_CHECK_STR(corJson.nlString, "\n");
  COR_CHECK_STR(corJson.stringBeforeColon, "");
  COR_CHECK_STR(corJson.stringAfterColon, " ");
  COR_CHECK(corJson.arraysOnOneLine == false);
  COR_CHECK_INT(corJson.shortArrayMaxLen, 80);
  COR_CHECK_INT(corJson.shortObjectMaxLen, 80);
}

COR_TEST(withItsOwnMemory)
{
  char     text[] = "{\"a\":[1,2,3]}";
  CorJson* corJsonP = corJsonCreate(NULL, NULL);

  COR_CHECK_STR(testFast(corJsonParse(corJsonP, text)), "{\"a\":[1,2,3]}");
  corAllocBufferReset(corJsonP->kallocP, false);
  free(corJsonP->kallocP);
  free(corJsonP);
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

COR_TEST(noMemory)                               // under valgrind: what was allocated before the failure is freed
{
  CorJson corJson;

  mallocMock = noMalloc;
  COR_CHECK(corJsonCreate(NULL, NULL) == NULL);
  COR_CHECK(corJsonCreate(&corJson, NULL) == NULL);
  callocMock = noCalloc;
  COR_CHECK(corJsonCreate(NULL, &testAlloc) == NULL);
}
#endif
