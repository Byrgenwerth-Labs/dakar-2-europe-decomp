// dakpart.h -- the particles of the game: where a system emits, and what its particles need to be drawn

#ifndef DAKPART_H
#define DAKPART_H

/*
================
DakPSetPos

Moves a system. The place it leaves is kept, for the particles that follow its movement
================
*/
static inline void DakPSetPos(sPartSys *pS, sVec3 *pPos)    // our name
{
    pS->opos = pS->pos;
    pS->pos = *pPos;
}

/*
================
DakSin

The sine from the table that DakPInit makes, with the other sign. A whole turn is 4096
================
*/
static inline f32 DakSin(s32 ang)    // our name
{
    return gPSys.anglelut[ang & 4095];
}

/*
================
DakCos

The cosine from the same table, with the other sign as well
================
*/
static inline f32 DakCos(s32 ang)    // our name
{
    return gPSys.anglelut[(ang + 1024) & 4095];
}

/*
================
DakBillToVerts

Writes the four corners of a square that faces the camera, turned by its angle
================
*/
static inline void DakBillToVerts(sBill *pBill, sVec4 *pVerts)    // our name
{
    __asm__ __volatile__(
        "lqc2         vf1, 0x00(%0)\n"
        "lqc2         vf2, 0x10(%0)\n"
        "lqc2         vf3, 0x20(%0)\n"
        "lqc2         vf14, 0x30(%0)\n"
        "vsubw.x      vf31, vf0, vf0w\n"
        "vsub.xyz     vf4, vf1, vf2\n"
        "vmul.xyz     vf5, vf4, vf4\n"
        "vaddz.x      vf5, vf5, vf5z\n"
        "vaddy.x      vf5, vf5, vf5y\n"
        "vrsqrt       Q, vf0w, vf5x\n"
        "vmulw.xy     vf7, vf3, vf2w\n"
        "vmulw.xy     vf6, vf3, vf1w\n"
        "vmul.xyz     vf28, vf0, vf0\n"
        "vaddy.x      vf28, vf28, vf7y\n"
        "vaddx.y      vf28, vf28, vf7x\n"
        "vsub.xy      vf3, vf6, vf28\n"
        "vwaitq\n"
        "vmulq.xyzw   vf4, vf4, Q\n"
        "vopmula.xyz  ACC, vf3, vf4\n"
        "vopmsub.xyz  vf28, vf4, vf3\n"
        "vopmula.xyz  ACC, vf28, vf4\n"
        "vopmsub.xyz  vf27, vf4, vf28\n"
        "vmulw.xyz    vf28, vf28, vf3w\n"
        "vmulw.xyz    vf27, vf27, vf14w\n"
        "vmulx.xyz    vf26, vf28, vf31x\n"
        "vmulx.xyz    vf25, vf27, vf31x\n"
        "vadd.xyz     vf15, vf1, vf28\n"
        "vadd.xyz     vf16, vf1, vf26\n"
        "vadd.xyz     vf17, vf1, vf28\n"
        "vadd.xyz     vf18, vf1, vf26\n"
        "vadd.xyz     vf15, vf15, vf27\n"
        "vadd.xyz     vf16, vf16, vf27\n"
        "vadd.xyz     vf17, vf17, vf25\n"
        "vadd.xyz     vf18, vf18, vf25\n"
        "sqc2         vf15, 0x00(%1)\n"
        "sqc2         vf16, 0x10(%1)\n"
        "sqc2         vf17, 0x20(%1)\n"
        "sqc2         vf18, 0x30(%1)\n"
        : : "r"(pBill), "r"(pVerts));
}

#endif
