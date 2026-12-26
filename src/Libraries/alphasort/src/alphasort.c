// alphasort.c -- lists of transparent objects, drawn from the farthest to the nearest

#include "common.h"
#include "maths/inc/vecmat.h"

static sAlphaEntry *AlphaSortChooseEntry(f32 distance);

sVec3 *gpCameraPos;
sAlphaEntry gAlphaList[1025];
sAlphaEntry gSkyList[2];
sAlphaEntry gStencilList[2];
sAlphaEntry gShadowList[2];
sAlphaEntry gAlphaBuffer[1000];
u32 gAlphaPos;

/*
================
AlphaSortChooseEntry

The entry of gAlphaList that stands for a distance: the first one for the farthest. NULL if it is too far away
================
*/
static sAlphaEntry *AlphaSortChooseEntry(f32 distance)
{
    f32 result;

    if (distance < 0.5f) {
        return &gAlphaList[1023];
    }
    if (distance > 1000.0f) {
        return NULL;
    }
    result = (1000.0f - distance) / (1000.0f - 0.5f);
    result *= 1023.0f;
    return &gAlphaList[(u32) result];
}

/*
================
AlphaSortInit

Prepares the lists
================
*/
void AlphaSortInit(void)
{
    AlphaSortSetup();
}

/*
================
AlphaSortTerm

Nothing to do
================
*/
void AlphaSortTerm(void)
{
}

/*
================
AlphaSortSetupList

Links count + 1 entries without an object
================
*/
static inline void AlphaSortSetupList(sAlphaEntry *pEntry, u32 count)    // our name
{
    sAlphaEntry *pNext = pEntry + 1;
    u32 i;

    pEntry->pPrev = NULL;
    for (i = 0; i < count; i++) {
        pEntry->dummyEntry = true;
        pEntry->pNext = pNext;
        pNext->pPrev = pEntry;
        pEntry = pNext;
        pNext = pEntry + 1;
    }
    pEntry->pNext = NULL;
    pEntry->dummyEntry = true;
}

/*
================
AlphaSortResetList

Links count + 1 entries without an object again
================
*/
static inline void AlphaSortResetList(sAlphaEntry *pEntry, u32 count)    // our name
{
    sAlphaEntry *pNext = pEntry + 1;
    u32 i;

    for (i = 0; i < count; i++) {
        pEntry->pNext = pNext;
        pNext->pPrev = pEntry;
        pEntry = pNext;
        pNext++;
    }
}

/*
================
AlphaSortSetup

Empties the lists
================
*/
void AlphaSortSetup(void)
{
    AlphaSortSetupList(gAlphaList, 1024);
    gAlphaPos = 0;
    AlphaSortSetupList(gSkyList, 1);
    AlphaSortSetupList(gShadowList, 1);
    AlphaSortSetupList(gStencilList, 1);
}

/*
================
AlphaSortReset

Takes the objects of the last frame out of the lists
================
*/
void AlphaSortReset(void)
{
    AlphaSortResetList(gAlphaList, 1024);
    gAlphaPos = 0;
    AlphaSortResetList(gSkyList, 1);
    AlphaSortResetList(gShadowList, 1);
    AlphaSortResetList(gStencilList, 1);
}

/*
================
AlphaSortInsertBefore

Puts an entry in front of another
================
*/
static inline void AlphaSortInsertBefore(sAlphaEntry *pTarget, sAlphaEntry *pSource)    // our name
{
    pSource->pNext = pTarget;
    pSource->pPrev = pTarget->pPrev;
    pTarget->pPrev = pSource;
    pSource->pPrev->pNext = pSource;
}

/*
================
AlphaSortAddEntry

Puts an object into the list for its distance from the camera, and leaves out one that is too far away. For pPos, 1 stands for the list
of the stencil and 2 for the one of the shadows
================
*/
void AlphaSortAddEntry(void *pObject, pFnRender pFunction, sVec3 *pPos)
{
    sAlphaEntry *pList;
    sAlphaEntry *pEntry;
    f32 distance;    // BUG: not set for the lists of the stencil and the shadows, but compared and stored below

    if (pPos == (sVec3 *) 1) {
        pList = gStencilList;
    } else if (pPos == (sVec3 *) 2) {
        pList = gShadowList;
    } else {
        distance = Vec3_Distance(pPos, gpCameraPos);
        pList = AlphaSortChooseEntry(distance);
        if (pList == NULL) {
            return;
        }
    }

    pList = pList->pNext;
    pEntry = &gAlphaBuffer[gAlphaPos++];

    pEntry->emptyObject = false;
    pEntry->dummyEntry = false;
    pEntry->distance = distance;
    pEntry->pObject = pObject;
    pEntry->pRenderFunction = pFunction;

    // BUG: this puts the nearer of two objects in one list first, so it is drawn first, too
    while (!pList->dummyEntry) {
        if (distance <= pList->distance) {
            break;
        }
        pList = pList->pNext;
    }
    AlphaSortInsertBefore(pList, pEntry);
}

/*
================
AlphaSortRenderList

Draws the objects of a list
================
*/
static inline void AlphaSortRenderList(sAlphaEntry *pEntry)    // our name
{
    sAlphaEntry *pNext;

    if (pEntry != NULL) {
        do {
            pNext = pEntry->pNext;

            if (!pEntry->dummyEntry && !pEntry->emptyObject) {
                pEntry->pRenderFunction(pEntry->pObject);
            }

            pEntry = pNext;
        } while (pNext != NULL);
    }
}

/*
================
AlphaSortRender

Draws all lists: sky, shadows, stencil, and what is transparent. Nothing puts an object into the list of the sky
================
*/
void AlphaSortRender(void)
{
    AlphaSortRenderList(gSkyList);
    AlphaSortRenderList(gShadowList);

    XEnable(X_ALPHA_TEST);
    XAlphaFunc(X_COMP_GREATER, 192);
    AlphaSortRenderList(gStencilList);
    XAlphaFunc(X_COMP_ALWAYS, 0);
    XDisable(X_ALPHA_TEST);

    XDepthMask(false);
    AlphaSortRenderList(gAlphaList);
    XDepthMask(true);
}
