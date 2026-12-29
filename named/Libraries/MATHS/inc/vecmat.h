#ifndef VECMAT_H
#define VECMAT_H

#include "maths.h"

extern "C" {

/*
================
Vec3_Sub

Subtracts the second vector from the first.
================
*/
static inline void Vec3_Sub(sVec3 *pDst, const sVec3 *pV1, const sVec3 *pV2)
{
    pDst->x = pV1->x - pV2->x;
    pDst->y = pV1->y - pV2->y;
    pDst->z = pV1->z - pV2->z;
}

/*
================
Vec3_Len

Returns the length of a vector.
================
*/
static inline f32 Vec3_Len(const sVec3 *pVec)
{
    return Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);
}

}

#endif
