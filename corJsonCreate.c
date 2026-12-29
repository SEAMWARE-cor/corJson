//
// FILE            corJsonCreate.c - init routine for the kjson library
//
// AUTHOR          Ken Zangelin
//
// Copyright 2019 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdlib.h>                              // malloc, calloc, free
#include <string.h>                              // memset
#include "corAlloc/CorAlloc.h"          // CorAlloc
#include "corAlloc/corAllocBufferInit.h"        // corAllocBufferInit

#include "corJson/CorJson.h"                // KJson
#include "corJson/corJsonReset.h"              // corJsonReset
#include "corJson/corJsonCreate.h"       // Own interface



// -----------------------------------------------------------------------------
//
// corJsonCreate -
//
// The idea is for each thread to have its own CorJson buffer.
//
CorJson* corJsonCreate(CorJson* corJsonP, CorAlloc* kaP)
{
  CorJson* allocatedP = NULL;

  if (corJsonP == NULL)
  {
    allocatedP = (CorJson*) calloc(1, sizeof(CorJson));
    corJsonP   = allocatedP;

    if (corJsonP == NULL)
      return NULL;
  }
  else
    memset(corJsonP, 0, sizeof(CorJson));

  if (kaP == NULL)
  {
    char* buf = malloc(sizeof(CorAlloc) + 1024 * 8);

    if (buf == NULL)
    {
      if (allocatedP != NULL) free(allocatedP);
      return NULL;
    }

    kaP = (CorAlloc*) buf;
    corAllocBufferInit(kaP, &buf[sizeof(CorAlloc)], 1024 * 8, 2048, NULL, "JSON Alloc Buffer");
  }

  corJsonP->kallocP = kaP;  // Its inital buffer should already be in place (in case pre-allocated)
  corJsonReset(corJsonP);   // The defaults

  return corJsonP;
}
