// mystore.h -- a list of items of one size, in a block of memory that grows with it

#ifndef MYSTORE_H
#define MYSTORE_H

/*
================
StorageReset

Forgets the items and keeps the memory
================
*/
static inline void StorageReset(sStorageSystem *pStore)    // our name
{
    pStore->pos = 0;
}

/*
================
StorageMakeSpace

Makes sure that there is space for more items: 256 bytes at first, then at least a quarter more each time
================
*/
static inline bool StorageMakeSpace(sStorageSystem *pStore, u32 count)    // our name
{
    u32 newSpace;

    count += pStore->pos;

    if (pStore->pData == NULL) {
        if (count * pStore->size < 256) {
            count = 256 / pStore->size;
        }
        pStore->space = count;
        return MemBlockAllocLo(&pStore->pData, count * pStore->size);
    } else if (pStore->space < count) {
        newSpace = pStore->space + pStore->space / 4;
        if (newSpace < count) {
            newSpace = count;
        }
        pStore->space = newSpace;
        return MemBlockGrow(&pStore->pData, newSpace * pStore->size);
    }
    return true;
}

/*
================
StorageAddItem

Copies an item to the end of the list
================
*/
static inline void StorageAddItem(sStorageSystem *pStore, void *pItem)    // our name
{
    if (StorageMakeSpace(pStore, 1)) {
        memcpy(pStore->pData + pStore->pos * pStore->size, pItem, pStore->size);
        pStore->pos++;
    }
}

#endif
