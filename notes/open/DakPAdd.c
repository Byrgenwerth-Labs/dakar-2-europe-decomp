// DakPAdd (ParisDakar2/CODE/MAIN/src/dakpart.c, 0x001242D8, 644 bytes): 12 of 161 instructions differ, all of them only by two registers that are
// swapped
//
// OPEN: the counter i has $a3 in the original and $a2 here; the address of pDying in the first loop and i * 8 in the second have $a2 and here $a3.
// The compiler's own dump says why (cc1 -dl): i has 16 weighted uses in a life of 32 instructions, i * 8 has 6 in 6. Both
// make a priority of 2.0, and the one that was made first wins, i. In the original i must live at least one instruction longer. So something that
// used i, or that stood in one of the two loops, left no instruction. With `pC->pDying[i]->dyingIndex = i;` in place of pS->dyingIndex (line 223)
// all registers are right, but the original loads the member (124364). With `pS->state = 1;` in the arm of the first loop they are right, too,
// because the 1 leaves the loop, but then there are two instructions too many. So the arm (lines 218 to 231) is the likely place.
// Tried without effect: one condition with &&, `continue`, `while`, the order of the comparisons, pMem set later, pC set in its declaration, a
// pointer to the class gGameVar, a local for the level, pointer arithmetic in place of [ ], an empty loop behind each statement, the size in a
// local, `i = 0` in front of the for.
// The line records agree with this version, but the size for MemBlockAllocLo was worked out in a statement of its own (line 235, the call is 237).
// It goes between DakPStop and DakPSysRender in dakpart.c.

#include "common.h"
#include "x/inc/xmem_ps2.inl"
#include "maths/inc/vecmat.h"
#include "dakpart.h"
#include "maths/inc/maths.h"

/*
================
DakPAdd

Starts a system of up to max particles at pP that emits along pN. A dying system of the same kind goes on where it is, without looking at the other
parameters; otherwise there is a new one, with the texture for this level if its description has one. NULL when there is no memory
================
*/
sPartSys *DakPAdd(sParticleSystemDesc *pD, sVec3 *pP, sVec3 *pN, u32 max)
{
    sPartSys *pS;
    sPartSysClass *pC;
    s32 i;
    sParticleSystemRampEntry *pEntry;
    char *pMem = NULL;

    pC = &gPSys;

    for (i = 0; i < pC->numdying; i++) {
        if (pC->pDying[i]) {
            if (pC->pDying[i]->pD == pD) {
                pS = pC->pDying[i];
                pC->pDying[i] = pC->pDying[pC->numdying - 1];
                if (pC->pDying[i]) {
                    pC->pDying[i]->dyingIndex = pS->dyingIndex;
                }
                pC->pDying[pC->numdying - 1] = NULL;
                pS->dyingIndex = -1;
                pC->numdying--;
                goto restart;
            }
        }
    }

    if (!MemBlockAllocLo((memHandle *) &pMem, sizeof(sPartSys) + max * sizeof(sPart))) {
        return NULL;
    }
    pS = (sPartSys *) pMem;
    pS->pPart = (sPart *) (pMem + sizeof(sPartSys));

    if (pD->pLvlTex) {
        pS->pTex = pD->pDefTex;
        for (i = 0; i < pD->pLvlTex->num; i++) {
            if (pD->pLvlTex->pTLvl[i].lvl == gGameVar.level) {
                pS->pTex = pD->pLvlTex->pTLvl[i].pT;
                break;
            }
        }
    } else {
        pS->pTex = pD->pDefTex;
    }

    pEntry = pD->pInitialEnergyRamp->pEntries;
    pS->lifestart = pEntry[0].value;
    pS->lifeend = pEntry[1].value;
    pS->tint = 1.0f;
    pS->tintA = 1.0f;
    pS->emitr = pD->emitterRate;
    pS->num = 0;
    pS->pD = pD;
    pS->speedscale = 1.0f;
    pS->sizescale = 1.0f;
    pS->rad = tanf(pD->velocityShapeData1 * RADIANS_PER_DEGREE);
    pS->pos = *pP;
    pS->nrm = *pN;
    pS->pss = 0;
    pS->maxpart = max;
    pS->startmax = max;
    pS->dyingIndex = -1;
    pC->numsys++;

    pS->pPrev = NULL;
    pS->pNext = pC->pFirst;
    if (pC->pFirst) {
        pC->pFirst->pPrev = pS;
    }
    pC->pFirst = pS;

restart:
    pS->pss = 0;
    pS->tle = 0.0f;
    pS->tss = 0.0f;
    pS->state = 1;

    return pS;
}

u32 usevu = 1;
u64 vuopt = 0;
u64 renobj = 0;
