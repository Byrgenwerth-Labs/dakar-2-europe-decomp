// storage.c -- a list of items of one size, in a block of memory that grows with it

#include "common.h"
#include "mystore.h"

/*
================
InitStorage

Starts an empty list
================
*/
bool InitStorage(sStorageSystem *pStore, u32 itemSize)
{
    pStore->pData = NULL;
    pStore->pos = 0;
    pStore->space = 0;
    pStore->size = itemSize;
    return true;
}

/*
================
StorageAddItems

Copies items to the end of the list
================
*/
bool StorageAddItems(sStorageSystem *pStore, void *pItem, u32 count)
{
    if (!StorageMakeSpace(pStore, count)) {
        return false;
    }
    memcpy(pStore->pData + pStore->pos * pStore->size, pItem, pStore->size * count);
    pStore->pos += count;
    return true;
}

/*
================
StorageFree

Gives the memory back
================
*/
bool StorageFree(sStorageSystem *pStore)
{
    if (pStore->pData != NULL) {
        MemBlockFree(&pStore->pData);
    }
    pStore->pos = 0;
    pStore->space = 0;
    return true;
}
