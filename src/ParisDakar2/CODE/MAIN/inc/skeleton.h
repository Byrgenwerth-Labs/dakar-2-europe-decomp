// skeleton.h -- what the figures offer to other files

#ifndef SKELETON_H
#define SKELETON_H

/*
================
SkeletonSetDetail

Gives the nodes of a figure the models of a level of detail. A node has four places for models; detail is the one to fill. lod is remembered, and the
same one isn't set again
================
*/
static inline void SkeletonSetDetail(sSkeleton *pSkeleton, sSkeletonDetailList *pDetailList, s32 detail, s32 lod)    // our name
{
    s32 node;

    if (pSkeleton->aDetailLod[detail] != lod) {
        for (node = 0; node < pSkeleton->numNodes; node++) {
            pSkeleton->pSkelNodes[node].pXMD[detail] = pDetailList->aDetail[node].pXMD;
            pSkeleton->pSkelNodes[node].aFlags[detail] = pDetailList->aDetail[node].flags;
        }
        pSkeleton->aDetailLod[detail] = lod;
    }
}

#endif
