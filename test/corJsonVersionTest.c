//
// FILE            corJsonVersionTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK

#include "corJson/version.h"            // corJsonVersion



COR_TEST(theVersionOfTheHeader)
{
  COR_CHECK_STR(corJsonVersion, CORJSON_VERSION);
}
