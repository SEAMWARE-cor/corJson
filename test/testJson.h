#ifndef CORJSON_TEST_TESTJSON_H_
#define CORJSON_TEST_TESTJSON_H_

//
// FILE            testJson.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// What the tests of corJson parse from and render into: memory that ends at a page that can't be accessed. One byte read past the
// NUL of the text, or written past the size the size functions gave, is a crash in any build - no sanitizer needed.
//
//   testParse(text)      a fresh CorJson (testJson), and the tree of the text - NULL: refused, see testJson.errorString
//   testParseMore(text)  the same CorJson again, as it is
//   testFast(treeP)      corJsonFastRender into a buffer of corJsonFastRenderSize bytes
//   testPretty(treeP)    corJsonRender into a buffer of corJsonRenderSize bytes, with testJson's configuration
//
#include <stdio.h>                      // snprintf
#include <stdlib.h>                     // abort
#include <string.h>                     // memcpy, strlen
#include <sys/mman.h>                   // mmap, mprotect
#include <unistd.h>                     // sysconf

#include "corBase/corUnitTest.h"        // COR_CHECK
#include "corAlloc/corAlloc.h"          // CorAlloc
#include "corAlloc/corAllocBufferInit.h"   // corAllocBufferInit
#include "corAlloc/corAllocBufferReset.h"  // corAllocBufferReset
#include "corTree/CorNode.h"            // CorNode

#include "corJson/CorJson.h"            // CorJson
#include "corJson/corJsonCreate.h"      // corJsonCreate
#include "corJson/corJsonParse.h"       // corJsonParse
#include "corJson/corJsonRender.h"      // corJsonRender, corJsonFastRender
#include "corJson/corJsonRenderSize.h"  // corJsonRenderSize, corJsonFastRenderSize



static CorJson   testJson;
static CorAlloc  testAlloc;
static char      testAllocBuf[8 * 1024];

static inline char* testGuarded(char** endPP, size_t size)
{
  size_t bytes = 4 * 1024 * 1024;

  if (*endPP == NULL)
  {
    size_t page = sysconf(_SC_PAGESIZE);
    char*  p    = mmap(NULL, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if ((p == MAP_FAILED) || (mprotect(p + bytes, page, PROT_NONE) != 0))
      abort();
    *endPP = p + bytes;
  }

  if (size > bytes)
    abort();
  return *endPP - size;
}

static inline CorNode* testParseMore(const char* text)
{
  static char* endP = NULL;
  size_t       size = strlen(text) + 1;
  char*        p    = testGuarded(&endP, size);

  memcpy(p, text, size);
  return corJsonParse(&testJson, p);
}

static inline void testInit(void)
{
  if (testAlloc.initBuf == NULL)
    corAllocBufferInit(&testAlloc, testAllocBuf, sizeof(testAllocBuf), 32 * 1024, NULL, "test");
  else
    corAllocBufferReset(&testAlloc, true);
  corJsonCreate(&testJson, &testAlloc);
}

static inline CorNode* testParse(const char* text)
{
  testInit();
  return testParseMore(text);
}

static inline const char* testFast(CorNode* treeP)
{
  static char* endP = NULL;
  int          size = corJsonFastRenderSize(treeP);
  char*        p    = testGuarded(&endP, size);

  memset(p, 'x', size);

  int len = corJsonFastRender(treeP, p);
  COR_CHECK_INT(len, strlen(p));
  return p;
}

static inline const char* testPretty(CorNode* treeP)
{
  static char* endP = NULL;
  int          size = corJsonRenderSize(&testJson, treeP);
  char*        p    = testGuarded(&endP, size);

  memset(p, 'x', size);
  corJsonRender(&testJson, treeP, p);
  return p;
}

static inline const char* testRoundTrip(const char* text)      // parsed and rendered compact; the error if it is refused
{
  CorNode* treeP = testParse(text);

  return (treeP != NULL) ? testFast(treeP) : testJson.errorString;
}

#endif  // CORJSON_TEST_TESTJSON_H_
