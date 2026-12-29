//
// FILE            corJsonParseTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // MAP_ANONYMOUS, mkdtemp, locale_t
#endif
#include <fcntl.h>                      // open
#include <float.h>                      // DBL_MAX
#include <limits.h>                     // LLONG_MIN
#include <math.h>                       // signbit
#include <pthread.h>                    // pthread_create

#include "corLog/corLogInit.h"          // corLogInit

#include "testJson.h"                   // testParse
#if defined(__linux__)
#include "mocks.h"                      // callocMock, newlocaleMock
#endif
#include "corJson/corJsonConfig.h"      // corJsonConfig



// -----------------------------------------------------------------------------
//
// Values
//
COR_TEST(theScalarsOnTheirOwn)
{
  CorNode* treeP = testParse(" \t\r\n \"abc\" \n");
  COR_CHECK_INT(treeP->type, CorString);
  COR_CHECK_STR(treeP->value.s, "abc");
  COR_CHECK_STR(treeP->name, "toplevel value");
  COR_CHECK_INT(testJson.status, CorJsonOk);
  COR_CHECK(testJson.tree == treeP);

  treeP = testParse("-17");
  COR_CHECK_INT(treeP->type, CorInt);
  COR_CHECK_INT(treeP->value.i, -17);

  treeP = testParse("2.5");
  COR_CHECK_INT(treeP->type, CorFloat);
  COR_CHECK(treeP->value.f == 2.5);

  treeP = testParse("true");
  COR_CHECK_INT(treeP->type, CorBoolean);
  COR_CHECK(treeP->value.b == true);

  treeP = testParse("false");
  COR_CHECK_INT(treeP->type, CorBoolean);
  COR_CHECK(treeP->value.b == false);

  COR_CHECK_INT(testParse("null")->type, CorNull);
}

COR_TEST(anObject)
{
  CorNode* treeP = testParse("{ \"a\" : 1 , \"b\" : { \"c\" : [ ] } }");
  CorNode* aP    = treeP->value.head;

  COR_CHECK_INT(treeP->type, CorObject);
  COR_CHECK_STR(treeP->name, "toplevel object");
  COR_CHECK_STR(aP->name, "a");
  COR_CHECK_INT(aP->value.i, 1);
  COR_CHECK_STR(aP->next->name, "b");
  COR_CHECK_INT(aP->next->type, CorObject);
  COR_CHECK_INT(aP->next->value.head->type, CorArray);
  COR_CHECK(treeP->value.tail == aP->next);
  COR_CHECK(aP->next->next == NULL);
  COR_CHECK_INT(aP->flags + aP->kind + aP->termId, 0);
}

COR_TEST(anArray)
{
  CorNode* treeP = testParse("[ 1 , \"x\" , [ ] , { } , null ]");

  COR_CHECK_INT(treeP->type, CorArray);
  COR_CHECK_STR(treeP->name, "toplevel array");
  COR_CHECK_INT(treeP->value.head->value.i, 1);
  COR_CHECK(treeP->value.head->name == NULL);
  COR_CHECK_INT(treeP->value.tail->type, CorNull);
  COR_CHECK_STR(testFast(treeP), "[1,\"x\",[],{},null]");
}

COR_TEST(emptyContainers)
{
  COR_CHECK(testParse("{}")->value.head == NULL);
  COR_CHECK(testParse("[]")->value.head == NULL);
  COR_CHECK_STR(testRoundTrip("\n[\n]\n"), "[]");
  COR_CHECK_STR(testRoundTrip("{\r}"), "{}");
}

COR_TEST(duplicateNamesAreBothKept)
{
  COR_CHECK_STR(testRoundTrip("{\"a\":1,\"a\":2}"), "{\"a\":1,\"a\":2}");
}

COR_TEST(membersInOrderAsConfigured)
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigSorted, NULL);
  COR_CHECK_STR(testFast(testParseMore("{\"b\":1,\"c\":[3,1,2],\"a\":{\"z\":1,\"y\":2}}")), "{\"a\":{\"y\":2,\"z\":1},\"b\":1,\"c\":[3,1,2]}");
  corJsonConfig(&testJson, CorJsonConfigSortedReverse, NULL);
  COR_CHECK_STR(testFast(testParseMore("{\"b\":1,\"c\":3,\"a\":2}")), "{\"c\":3,\"b\":1,\"a\":2}");
  corJsonConfig(&testJson, CorJsonConfigUnsorted, NULL);
  COR_CHECK_STR(testFast(testParseMore("{\"b\":1,\"c\":3,\"a\":2}")), "{\"b\":1,\"c\":3,\"a\":2}");
}



// -----------------------------------------------------------------------------
//
// Numbers - RFC 8259 § 6
//
static void intIs(const char* text, long long value)
{
  CorNode* nodeP = testParse(text);

  COR_CHECK_STR((nodeP != NULL) ? corTreeValueType(nodeP->type) : text, corTreeValueType(CorInt));
  if (nodeP != NULL)
    COR_CHECK_INT(nodeP->value.i, value);
}

static void floatIs(const char* text, double value)
{
  CorNode* nodeP = testParse(text);

  COR_CHECK_STR((nodeP != NULL) ? corTreeValueType(nodeP->type) : text, corTreeValueType(CorFloat));
  if ((nodeP != NULL) && (nodeP->value.f != value))
  {
    char got[128], want[128];

    snprintf(got,  sizeof(got),  "%s: %.17g", text, nodeP->value.f);
    snprintf(want, sizeof(want), "%s: %.17g", text, value);
    COR_CHECK_STR(got, want);
  }
}

static void refused(const char* text, const char* error, int errorPos)
{
  COR_CHECK_STR((testParse(text) == NULL) ? "refused" : text, "refused");
  COR_CHECK_INT(testJson.status, CorJsonParseError);
  COR_CHECK_STR(testJson.errorString, error);
  COR_CHECK_INT(testJson.errorPos, errorPos);
}

COR_TEST(integers)
{
  intIs("0", 0);
  intIs("-0", 0);
  intIs("9223372036854775807", LLONG_MAX);
  intIs("-9223372036854775808", LLONG_MIN);
  intIs("5e3", 5000);
  intIs("5E+3", 5000);
  intIs("5e0", 5);
  intIs("0e18", 0);
  intIs("1e18", 1000000000000000000LL);
  intIs("9e18", 9000000000000000000LL);
  intIs("-9e18", -9000000000000000000LL);
  intIs("922337203685477580e1", 9223372036854775800LL);
  intIs("1e00000000000000000002", 100);
}

COR_TEST(integersThatDoNotFitAreFloats)
{
  floatIs("9223372036854775808", 9223372036854775808.0);
  floatIs("-9223372036854775809", -9223372036854775808.0);
  floatIs("12345678901234567890", 12345678901234567890.0);
  floatIs("12345678901234567890e2", 1234567890123456789000.0);
  floatIs("10e18", 1e19);
  floatIs("1e19", 1e19);
  floatIs("-1e30", -1e30);
}

COR_TEST(floats)
{
  floatIs("0.1", 0.1);
  floatIs("-0.1", -0.1);
  floatIs("1.0", 1);
  floatIs("5e-3", 0.005);
  floatIs("5.25e3", 5250);
  floatIs("9007199254740.993", 9007199254740.993);
  floatIs("9007199254740.9921", 9007199254740.9921);
  floatIs("9007199254740.9931", 9007199254740.9931);
  floatIs("0.0000000000000000000001", 1e-22);
  floatIs("0.00000000000000000000001", 1e-23);
  floatIs("0.000000000000000000000000000001", 1e-30);
  floatIs("1.7976931348623157e308", DBL_MAX);
  floatIs("4.9e-324", 4.9e-324);
  floatIs("1e-400", 0);
  floatIs("1e-99999999999999999999", 0);
  floatIs("0.3333333333333333333333333333333333333333333333333333333333333", 1.0 / 3);
  COR_CHECK(signbit(testParse("-0.0")->value.f) != 0);
}

COR_TEST(aFloatIsTheNearestDouble)               // as strtod reads it, whatever the number of digits
{
  unsigned long long seed = 88172645463325252ULL;

  for (int ix = 0; ix < 20000; ix++)
  {
    char text[128];

    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;

    int                decimals = 1 + (int) ((seed >> 58) % 25);
    unsigned long long intPart  = (seed & 0xFFFFFFFFFFFFULL) >> (seed >> 60);

    snprintf(text, sizeof(text), "%s%llu.%0*llu%s", (seed & 1) ? "-" : "", intPart, decimals, (seed >> 20) % 1000000007, (ix % 7 == 0) ? "e-5" : "");
    floatIs(text, strtod(text, NULL));
  }
}

COR_TEST(numbersThatAreNot)
{
  refused("-",        "JSON Parse Error: invalid number - no digits", 2);
  refused("-a",       "JSON Parse Error: invalid number - no digits", 2);
  refused("--1",      "JSON Parse Error: invalid number - no digits", 2);
  refused("-.5",      "JSON Parse Error: invalid number - no digits", 2);
  refused("1.",       "JSON Parse Error: invalid number - no digits after the decimal point", 3);
  refused("1.e3",     "JSON Parse Error: invalid number - no digits after the decimal point", 3);
  refused("1e",       "JSON Parse Error: invalid number - missing exponent", 3);
  refused("1e+",      "JSON Parse Error: invalid number - missing exponent", 4);
  refused("1.5E-",    "JSON Parse Error: invalid number - missing exponent", 6);
  refused("1e--1",    "JSON Parse Error: invalid number - missing exponent", 4);
  refused("01",       "JSON Parse Error: numbers cannot have leading zeroes", 1);
  refused("-007",     "JSON Parse Error: numbers cannot have leading zeroes", 2);
  refused("00",       "JSON Parse Error: numbers cannot have leading zeroes", 1);
  refused("0x1",      "JSON Parse Error: hex numbers are not admitted", 1);
  refused("-0X1",     "JSON Parse Error: hex numbers are not admitted", 2);
  refused("[1e400]",  "JSON Parse Error: number out of range", 2);
  refused("[-1e400]", "JSON Parse Error: number out of range", 2);
  refused("+1",       "JSON Parse Error: invalid value", 1);
  refused(".5",       "JSON Parse Error: invalid value", 1);
  refused("NaN",      "JSON Parse Error: invalid value", 1);
  refused("Infinity", "JSON Parse Error: invalid value", 1);
  refused("1 2",      "garbage after document end: '2'", 3);
  refused("1a",       "garbage after document end: 'a'", 2);
}

#if defined(__linux__)
static locale_t noLocale(int mask, const char* name, locale_t base)
{
  (void) mask;
  (void) name;
  (void) base;
  return (locale_t) 0;
}

COR_TEST(floatsWithoutTheCLocale)
{
  newlocaleMock = noLocale;
  floatIs("1.5e-3", 0.0015);
}
#endif


// -----------------------------------------------------------------------------
//
// Strings
//
COR_TEST(escapes)
{
  COR_CHECK_STR(testParse("\"\\\"\\\\\\/\\b\\f\\n\\r\\t\"")->value.s, "\"\\/\b\f\n\r\t");
  COR_CHECK_STR(testParse("\"a\\u0041\\u00e5\\u20AC\\uffff-\"")->value.s, "aA\xC3\xA5\xE2\x82\xAC\xEF\xBF\xBF-");
  COR_CHECK_STR(testParse("\"\\uD83D\\ude00\\ud800\\udc00\\uDBFF\\uDFFF.\"")->value.s, "\xF0\x9F\x98\x80\xF0\x90\x80\x80\xF4\x8F\xBF\xBF.");
  COR_CHECK_STR(testParse("\"\\u007f\\u0080\\u07ff\\u0800\"")->value.s, "\x7F\xC2\x80\xDF\xBF\xE0\xA0\x80");
  COR_CHECK_STR(testParse("{\"\\u0061\\\"\\n\":1}")->value.head->name, "a\"\n");
}

COR_TEST(escapesThatAreNot)                      // the position: the character after the backslash
{
  refused("\"ab\\x\"",               "JSON Parse Error: invalid escape sequence", 4);
  refused("\"\\",                    "JSON Parse Error: invalid escape sequence", 2);
  refused("\"\\u12G4\"",             "JSON Parse Error: invalid escaped hexadecimal", 2);
  refused("\"\\u123\"",              "JSON Parse Error: invalid escaped hexadecimal", 2);
  refused("\"\\uDC00\"",             "JSON Parse Error: unexpected low surrogate", 2);
  refused("\"\\uDFFF\"",             "JSON Parse Error: unexpected low surrogate", 2);
  refused("\"\\uD800\"",             "JSON Parse Error: missing low surrogate", 2);
  refused("\"\\uD800\\n\"",          "JSON Parse Error: missing low surrogate", 2);
  refused("\"\\uD800\\u0041\"",      "JSON Parse Error: invalid surrogate pair", 2);
  refused("\"\\uD800\\uE000\"",      "JSON Parse Error: invalid surrogate pair", 2);
  refused("\"\\uD800\\u12\"",        "JSON Parse Error: invalid surrogate pair", 2);
  refused("{\"a\\q\":1}",            "JSON Parse Error: invalid escape sequence", 4);
}

COR_TEST(aTextCutInsideAnEscape)                 // nothing is read past the end of the text - see testJson.h
{
  const char* text = "\"\\uD83D\\uDE00";

  for (size_t len = 2; len < strlen(text); len++)
  {
    char cut[32];

    snprintf(cut, sizeof(cut), "%.*s", (int) len, text);
    COR_CHECK(testParse(cut) == NULL);
    snprintf(cut, sizeof(cut), "{%.*s", (int) len, text);
    COR_CHECK(testParse(cut) == NULL);
  }
}

COR_TEST(stringsThatAreNot)
{
  refused("\"abc",        "JSON Parse Error: no ending citation-mark found for string value", 5);
  refused("\"a\tb\"",     "JSON Parse Error: tabulator in string value", 3);
  refused("\"a\nb\"",     "JSON Parse Error: new-line in string value", 3);
  refused("{\"a\tb\":1}", "JSON Parse Error: tabulator in member name", 4);
  refused("{\"a\nb\":1}", "JSON Parse Error: new-line in member name", 4);
  refused("{\"ab",        "JSON Parse Error: no ending citation-mark found for name of member", 5);
}

COR_TEST(bytesAbove127AreKept)
{
  COR_CHECK_STR(testParse("\"\xC3\xA5\xE2\x82\xAC\"")->value.s, "\xC3\xA5\xE2\x82\xAC");
}



// -----------------------------------------------------------------------------
//
// Structure
//
COR_TEST(structuresThatAreNot)
{
  refused("   ",           "JSON Parse Error: invalid value", 4);
  refused("nul",           "JSON Parse Error: invalid value", 1);
  refused("nulL",          "JSON Parse Error: invalid value", 1);
  refused("tru",           "JSON Parse Error: invalid value", 1);
  refused("trUe",          "JSON Parse Error: invalid value", 1);
  refused("fals",          "JSON Parse Error: invalid value", 1);
  refused("falsy",         "JSON Parse Error: invalid value", 1);
  refused("[",             "JSON Parse Error: invalid value", 2);
  refused("[1",            "JSON Parse Error: expecting comma or end of array", 3);
  refused("[1 2]",         "JSON Parse Error: expecting comma or end of array", 4);
  refused("[1}",           "JSON Parse Error: expecting comma or end of array", 3);
  refused("[1,]",          "JSON Parse Error: trailing comma", 4);
  refused("[1,,2]",        "JSON Parse Error: invalid value, double comma?", 4);
  refused("[,1]",          "JSON Parse Error: invalid value, double comma?", 2);
  refused("{",             "JSON Parse Error: no starting citation-mark found for name of member", 2);
  refused("{a:1}",         "JSON Parse Error: no starting citation-mark found for name of member", 2);
  refused("{\"a\":1,}",    "JSON Parse Error: no starting citation-mark found for name of member", 8);
  refused("{\"a\" 1}",     "JSON Parse Error: no colon found after name of member", 6);
  refused("{\"a\"",        "JSON Parse Error: no colon found after name of member", 5);
  refused("{\"a\":}",      "JSON Parse Error: invalid value", 6);
  refused("{\"a\":1",      "JSON Parse Error: expecting comma or end of object", 7);
  refused("{\"a\":1]",     "JSON Parse Error: expecting comma or end of object", 7);
  refused("{\"a\":[1}}",   "JSON Parse Error: expecting comma or end of array", 8);
  refused("[{\"a\":{]}]",  "JSON Parse Error: no starting citation-mark found for name of member", 8);
  refused("[] x",          "garbage after document end: 'x'", 4);
}

COR_TEST(noText)
{
  testInit();
  strcpy(testJson.errorString, "of an earlier parse");
  testJson.errorPos = 17;
  COR_CHECK(corJsonParse(&testJson, NULL) == NULL);
  COR_CHECK_INT(testJson.status, CorJsonParseError);
  COR_CHECK_STR(testJson.errorString, "JSON Parse Error: no JSON text");
  COR_CHECK_INT(testJson.errorPos, 0);

  COR_CHECK(testParse("") == NULL);
  COR_CHECK_INT(testJson.status, CorJsonParseError);
  COR_CHECK_STR(testJson.errorString, "JSON Parse Error: no JSON text");
}

COR_TEST(theLineOfTheError)
{
  testParse("[1,\n2,\n\n x]");
  COR_CHECK_INT(testJson.lineNo, 4);
  testParse("x");
  COR_CHECK_INT(testJson.lineNo, 1);
  testParse("{\n\"a\":\n1\n\n");
  COR_CHECK_INT(testJson.lineNo, 5);
  testParse("[1,\n\n]");                         // a trailing comma: the line of the comma
  COR_CHECK_INT(testJson.lineNo, 1);
}

static int  errors;
static int  errorLine;
static int  errorPos;
static char errorRest[32];

static void errorCallback(CorJson* corJsonP, int lineNo, int bufPos, char* errorString, char* restOfBuffer)
{
  ++errors;
  errorLine = lineNo;
  errorPos  = bufPos;
  COR_CHECK(errorString == corJsonP->errorString);
  snprintf(errorRest, sizeof(errorRest), "%s", restOfBuffer);
}

COR_TEST(everyParseReportsItsOwnError)           // a CorJson parses many texts
{
  testInit();
  corJsonConfig(&testJson, CorJsonConfigErrorFunction, (char*) errorCallback);

  COR_CHECK(testParseMore("[1,\n2,\n\n[[x]]]") == NULL);
  COR_CHECK_INT(errors, 1);
  COR_CHECK_INT(errorLine, 4);
  COR_CHECK_INT(errorPos, 11);
  COR_CHECK_STR(errorRest, "x]]]");

  COR_CHECK(testParseMore("[1,\n2]") != NULL);
  COR_CHECK_INT(errors, 1);
  COR_CHECK_STR(testJson.errorString, "");

  COR_CHECK(testParseMore("[\ny]") == NULL);
  COR_CHECK_INT(errors, 2);
  COR_CHECK_INT(errorLine, 2);
  COR_CHECK_INT(errorPos, 3);
  COR_CHECK_INT(testJson.errorPos, 3);
  COR_CHECK_STR(errorRest, "y]");
}

COR_TEST(theErrorString)
{
  char longText[400];

  testInit();
  memset(longText, 'a', sizeof(longText));
  longText[sizeof(longText) - 1] = 0;
  corJsonErrorStringSet(&testJson, longText);
  COR_CHECK_INT(strlen(testJson.errorString), sizeof(testJson.errorString) - 1);
  corJsonErrorStringSet(&testJson, NULL);
  COR_CHECK_STR(testJson.errorString, "");
}



// -----------------------------------------------------------------------------
//
// Nesting
//
static const char* nested(int levels, const char* open, const char* innermost, const char* close)
{
  static char text[8192];
  int         len = 0;

  for (int ix = 0; ix < levels; ix++)
    len += snprintf(&text[len], sizeof(text) - len, "%s", open);
  len += snprintf(&text[len], sizeof(text) - len, "%s", innermost);
  for (int ix = 0; ix < levels; ix++)
    len += snprintf(&text[len], sizeof(text) - len, "%s", close);
  return text;
}

COR_TEST(aHundredLevels)
{
  COR_CHECK(testParse(nested(100, "[", "1", "]")) != NULL);
  COR_CHECK(testParse(nested(100, "{\"a\":", "1", "}")) != NULL);
  COR_CHECK(testParse(nested(50, "[{\"a\":", "1", "}]")) != NULL);

  COR_CHECK(testParse(nested(101, "[", "", "]")) == NULL);
  COR_CHECK_INT(testJson.status, CorJsonMaxDepthExceeded);
  COR_CHECK_STR(testJson.errorString, "JSON Parse Error: nested deeper than 100 levels");
  COR_CHECK_INT(testJson.errorPos, 101);
  COR_CHECK(testParse(nested(101, "{\"a\":", "1", "}")) == NULL);
  COR_CHECK_INT(testJson.status, CorJsonMaxDepthExceeded);
}

COR_TEST(siblingsAreNotLevels)
{
  static char text[2048];

  strcpy(text, "[");
  for (int ix = 0; ix < 200; ix++)
    strcat(text, (ix % 2 == 0) ? "[[]]," : "{},");
  strcat(text, "1]");
  COR_CHECK(testParse(text) != NULL);
}

static void* onASmallStack(void* textP)
{
  CorNode* treeP = testParse((char*) textP);

  if (treeP == NULL)
    return NULL;
  testFast(treeP);
  testPretty(treeP);
  return treeP;
}

COR_TEST(theDeepestTreeOnASmallStack)            // a request runs on a stack of 256 KiB
{
  pthread_t      tid;
  pthread_attr_t attr;
  void*          resultP = NULL;

  pthread_attr_init(&attr);
  COR_CHECK_INT(pthread_attr_setstacksize(&attr, 256 * 1024), 0);
  COR_CHECK_INT(pthread_create(&tid, &attr, onASmallStack, (void*) nested(50, "{\"a\":[", "1.5", "]}")), 0);
  pthread_join(tid, &resultP);
  COR_CHECK(resultP != NULL);

  COR_CHECK_INT(pthread_create(&tid, &attr, onASmallStack, (void*) nested(1000, "[", "", "]")), 0);
  pthread_join(tid, &resultP);
  COR_CHECK(resultP == NULL);
  pthread_attr_destroy(&attr);
}



// -----------------------------------------------------------------------------
//
// The member-name hook
//
static char keys[256];

static bool keyRecord(CorJson* corJsonP, CorNode* containerP, CorNode* nodeP, int depth)
{
  int len = strlen(keys);

  COR_CHECK(containerP->value.tail == nodeP);
  COR_CHECK_INT(nodeP->type, CorNone);
  snprintf(&keys[len], sizeof(keys) - len, "%s%d%s ", nodeP->name, depth, (char*) corJsonP->keyDataP);
  if (strcmp(nodeP->name, "type") == 0)
    nodeP->termId = 7;
  if (strcmp(nodeP->name, "no") == 0)
    return false;
  if (strcmp(nodeP->name, "no%s") == 0)
  {
    corJsonErrorStringSet(corJsonP, "refused: no%s%s%s%s%n");
    return false;
  }
  return true;
}

COR_TEST(everyNameIsHooked)
{
  testInit();
  testJson.keyF     = keyRecord;
  testJson.keyDataP = "!";

  CorNode* treeP = testParseMore("[{\"t\\u0079pe\":1,\"b\":{\"c\":[{\"d\":0}]}}]");
  COR_CHECK_STR(keys, "type2! b2! c3! d5! ");
  COR_CHECK_INT(treeP->value.head->value.head->termId, 7);
}

COR_TEST(aNameRefused)
{
  testInit();
  testJson.keyF     = keyRecord;
  testJson.keyDataP = "";

  COR_CHECK(testParseMore("{\"a\":{\"no\":1}}") == NULL);
  COR_CHECK_INT(testJson.status, CorJsonParseError);
  COR_CHECK_STR(testJson.errorString, "JSON Parse Error: member name refused");
  COR_CHECK_INT(testJson.errorPos, 11);
  COR_CHECK(testParseMore("{\"no%s\":1}") == NULL);
  COR_CHECK_STR(testJson.errorString, "refused: no%s%s%s%s%n");
}



// -----------------------------------------------------------------------------
//
// The log
//
static const char* logged(const char* traceLevels, const char* text, CorJsonKeyFunction keyF)
{
  static char log[256 * 1024];
  char        dir[]  = "/tmp/corJsonTestXXXXXX";
  char        path[128];

  if (mkdtemp(dir) == NULL)
    return "no directory";
  snprintf(path, sizeof(path), "%s/parse.log", dir);
  COR_CHECK_INT(corLogInit("parse", dir, false, NULL, traceLevels, false, false), 0);

  testInit();
  testJson.keyF     = keyF;
  testJson.keyDataP = "";
  testParseMore(text);

  int fd  = open(path, O_RDONLY);
  int len = 0;
  int nb;

  while ((nb = read(fd, &log[len], sizeof(log) - 1 - len)) > 0)
    len += nb;
  log[len] = 0;

  close(fd);
  unlink(path);
  rmdir(dir);
  return log;
}

COR_TEST(theTracesOfAParse)
{
  const char* log = logged("50-63", "{\"a\":[1,2.5,\"x\\n\",true,false,null,{},[5e3]],\"b\\n\":{\"c\":1}}", NULL);

#if defined(COR_T_ON)
  COR_CHECK(strstr(log, "Parsed an INTEGER value '1'") != NULL);
#else
  COR_CHECK_STR(log, "");
#endif
}

COR_TEST(anErrorOfTheHookIsTextInTheLog)         // not a format
{
  const char* log = logged(NULL, "{\"a\":{\"no%s\":1}}", keyRecord);

  COR_CHECK(strstr(log, "refused: no%s%s%s%s%n") != NULL);
}

COR_TEST(theLogOfARefusedTextIsShort)            // each level of nesting logs - but not all the rest of the text
{
  static char text[100 * 1024];
  int         len = 0;

  for (int ix = 0; ix < 90; ix++)
    len += snprintf(&text[len], sizeof(text) - len, "{\"a\":");
  text[len++] = 'x';
  memset(&text[len], 'y', sizeof(text) - len - 1);

  const char* log = logged(NULL, text, NULL);
  COR_CHECK(strstr(log, "invalid value") != NULL);
  COR_CHECK(strlen(log) < 64 * 1024);
}



// -----------------------------------------------------------------------------
//
// Out of memory
//
#if defined(__linux__)
static void* noCalloc(size_t n, size_t size)
{
  (void) n;
  (void) size;
  return NULL;
}

static void* noMalloc(size_t size)
{
  (void) size;
  return NULL;
}

COR_TEST(outOfMemoryAtEveryNode)
{
  const char* text  = "{\"a\":[1,{\"b\":[]}],\"c\":{\"d\":2}}";       // 7 nodes

  for (int nodes = 0; nodes <= 7; nodes++)
  {
    testInit();
    testAlloc.bytesLeft = nodes * sizeof(CorNode);
    callocMock = noCalloc;
    mallocMock = noMalloc;
    CorNode* treeP = testParseMore(text);
    callocMock = NULL;
    mallocMock = NULL;

    COR_CHECK_INT(treeP != NULL, nodes == 7);
    COR_CHECK_INT(testJson.status, (nodes == 7) ? CorJsonOk : CorJsonAllocError);
    COR_CHECK_STR(testJson.errorString, (nodes == 7) ? "" : "JSON Parse Error: out of memory");
  }
}
#endif



// -----------------------------------------------------------------------------
//
// Any text at all: refused with a reason, or a tree that renders to a text of the same tree
//
static void refusedOrRendered(const char* text)
{
  static char first[4096];
  CorNode*    treeP = testParse(text);

  if (treeP == NULL)
  {
    COR_CHECK(testJson.errorString[0] != 0);
    COR_CHECK(testJson.status != CorJsonOk);
    COR_CHECK((testJson.errorPos >= 0) && (testJson.errorPos <= (int) strlen(text) + 1));
    return;
  }

  snprintf(first, sizeof(first), "%s", testFast(treeP));
  testPretty(treeP);
  COR_CHECK_STR(testRoundTrip(first), first);
}

static const char* anyText = "{\"a\":[1,-2.5e-1,0.1e2,\"x\\n\\u00e5\\uD83D\\uDE00\"],\"b\":{\"\\u0063\":null,\"d\":[true,false,{}]},\"e\" : 0}";

COR_TEST(everyTruncation)
{
  char cut[128];

  COR_CHECK_STR(testRoundTrip(anyText), "{\"a\":[1,-0.25,10,\"x\\n\xC3\xA5\xF0\x9F\x98\x80\"],\"b\":{\"c\":null,\"d\":[true,false,{}]},\"e\":0}");
  for (size_t len = 0; len < strlen(anyText); len++)
  {
    snprintf(cut, sizeof(cut), "%.*s", (int) len, anyText);
    COR_CHECK(testParse(cut) == NULL);
    refusedOrRendered(cut);
  }
}

COR_TEST(everyByteReplaced)
{
  char text[128];

  for (size_t ix = 0; ix < strlen(anyText); ix++)
  {
    for (int byte = 0; byte < 256; byte++)
    {
      strcpy(text, anyText);
      text[ix] = (char) byte;
      refusedOrRendered(text);
    }
  }
}
