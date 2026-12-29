//
// FILE            corJsonSaxTest.c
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
#include "corJson/corJsonSax.h"         // corJsonSaxEventName



COR_TEST(everyEventHasItsName)
{
  COR_CHECK_STR(corJsonSaxEventName(CorJsonSaxStart),      "SAX Parse Start");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonSaxEnd),        "SAX Parse End");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonSaxError),      "Parse Error");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonObjectStart),   "Object Start");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonObjectEnd),     "Object End");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonArrayStart),    "Array Start");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonArrayEnd),      "Array End");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonStringValue),   "String Value");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonFloatValue),    "Float Value");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonIntegerValue),  "Integer Value");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonNullValue),     "Null Value");
  COR_CHECK_STR(corJsonSaxEventName(CorJsonBoolValue),     "Bool Value");
  COR_CHECK_STR(corJsonSaxEventName((CorJsonSaxEvent) 12), "Unknown Sax Event");
}



static char saxLog[1024];

static int saxRecord(CorJson* corJsonP, CorJsonSaxEvent event, char* name, CorValue* valueP, bool inArray)
{
  int len = strlen(saxLog);

  (void) corJsonP;
  len += snprintf(&saxLog[len], sizeof(saxLog) - len, "%s%s%s", (inArray == true) ? "-" : "", (name != NULL) ? name : "", (name != NULL) ? ":" : "");

  char* p    = &saxLog[len];
  int   size = sizeof(saxLog) - len;

  switch (event)
  {
  case CorJsonSaxStart:      snprintf(p, size, "< ");                                     break;
  case CorJsonSaxEnd:        snprintf(p, size, ">");                                      break;
  case CorJsonSaxError:      snprintf(p, size, "error");                                  break;
  case CorJsonObjectStart:   snprintf(p, size, "{ ");                                     break;
  case CorJsonObjectEnd:     snprintf(p, size, "} ");                                     break;
  case CorJsonArrayStart:    snprintf(p, size, "[ ");                                     break;
  case CorJsonArrayEnd:      snprintf(p, size, "] ");                                     break;
  case CorJsonStringValue:   snprintf(p, size, "'%s' ", valueP->s);                       break;
  case CorJsonFloatValue:    snprintf(p, size, "%g ", valueP->f);                         break;
  case CorJsonIntegerValue:  snprintf(p, size, "%lld ", valueP->i);                       break;
  case CorJsonNullValue:     snprintf(p, size, "null ");                                  break;
  case CorJsonBoolValue:     snprintf(p, size, "%s ", (valueP->b == true) ? "T" : "F");   break;
  }

  return 0;
}

static const char* saxEvents(const char* text)
{
  testInit();
  COR_CHECK_INT(corJsonConfig(&testJson, CorJsonConfigSaxFunction, (char*) saxRecord), CorJsonOk);
  saxLog[0] = 0;
  testParseMore(text);
  return saxLog;
}

COR_TEST(theEventsOfAnObject)
{
  COR_CHECK_STR(saxEvents("{\"a\":1,\"b\":\"x\",\"c\":{},\"d\":[],\"e\":null,\"f\":true,\"g\":2.5,\"h\":{\"i\":false}}"),
                "< toplevel object:{ a:1 b:'x' c:{ c:} d:[ d:] e:null f:T g:2.5 h:{ i:F h:} toplevel object:} >");
}

COR_TEST(theEventsOfAnArray)
{
  COR_CHECK_STR(saxEvents("[1,\"x\",{},[],null,true,2.5,[false]]"),
                "< toplevel array:[ -1 -'x' -{ -} -[ -] -null -T -2.5 -[ -F -] toplevel array:] >");
  COR_CHECK_STR(saxEvents("7"),   "< toplevel value:7 >");
}

COR_TEST(anErrorIsOneEvent)
{
  COR_CHECK_STR(saxEvents("[[[1,]]]"), "< toplevel array:[ -[ -[ -1 error");
  COR_CHECK_STR(saxEvents("{} x"),     "< toplevel object:{ toplevel object:} error");
}
