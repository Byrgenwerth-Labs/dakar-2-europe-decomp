// StringGroup.c -- a resource that is a list of string tables

#include "common.h"

/*
================
MLTConstructDaemon

Adds the string tables of a list, which has the numbers of their resources and ends with 0
================
*/
void *MLTConstructDaemon(void *pData)
{
    sStringTable **pStringTableList = pData;
    sStringTable *pStringTable;    // our name

    while (*pStringTableList) {
        pStringTable = ResFixup((u32) *pStringTableList++);
        StringTableAdd(pStringTable);
    }

    return pData;
}
