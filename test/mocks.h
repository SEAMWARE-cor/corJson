#ifndef CORJSON_TEST_MOCKS_H_
#define CORJSON_TEST_MOCKS_H_

//
// FILE            mocks.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// The functions that a test can replace - see COR_MOCK in corBase/corUnitTest.h. One line each: the makefile reads them.
//
#include <locale.h>                     // locale_t
#include <stddef.h>                     // size_t

#include "corBase/corUnitTest.h"        // COR_MOCK

COR_MOCK(void*, malloc, (size_t size), (size))
COR_MOCK(void*, calloc, (size_t n, size_t size), (n, size))
COR_MOCK(locale_t, newlocale, (int mask, const char* name, locale_t base), (mask, name, base))

#endif  // CORJSON_TEST_MOCKS_H_
