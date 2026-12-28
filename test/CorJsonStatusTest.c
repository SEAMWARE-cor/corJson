//
// FILE            CorJsonStatusTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK

#include "corJson/CorJsonStatus.h"      // corJsonStatus



COR_TEST(everyStatusHasItsText)
{
  COR_CHECK_STR(corJsonStatus(CorJsonOk),                 "OK");
  COR_CHECK_STR(corJsonStatus(CorJsonBadParam),           "Bad Parameter");
  COR_CHECK_STR(corJsonStatus(CorJsonAllocError),         "Alloc Error");
  COR_CHECK_STR(corJsonStatus(CorJsonParseError),         "Parse Error");
  COR_CHECK_STR(corJsonStatus(CorJsonBufSizeTooSmall),    "Buf Size Too Small");
  COR_CHECK_STR(corJsonStatus(CorJsonAlreadyConfigured),  "Already Configured");
  COR_CHECK_STR(corJsonStatus(CorJsonAlreadyInitialized), "Already Initialized");
  COR_CHECK_STR(corJsonStatus(CorJsonNullPointer),        "Null Pointer");
  COR_CHECK_STR(corJsonStatus(CorJsonMaxDepthExceeded),   "Max Depth Exceeded");
  COR_CHECK_STR(corJsonStatus(CorJsonInvalidUtf8),        "Invalid UTF-8");
  COR_CHECK_STR(corJsonStatus(CorJsonInvalidNumber),      "Invalid Number");
  COR_CHECK_STR(corJsonStatus(CorJsonBufferOverflow),     "Buffer Overflow");
}

COR_TEST(anUnknownStatus)
{
  COR_CHECK_STR(corJsonStatus((CorJsonStatus) 12), "Unknown Error");
}
