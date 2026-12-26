// WorldTrainRender (ParisDakar2/CODE/MAIN/src/World.c, 0x0017C600, 312 bytes): 20 of 78 instructions differ
//
// OPEN: the original takes the train's address twice, once at the top for the tests (17C614, in $a1) and once more on line 2732 for the rest (17C678, in $s1). Here one pointer in $s1 serves for both, so everything behind line 2732
// is the original's, and the 20 instructions differ in front of it. With gTrain written out everywhere 36 instructions differ, with the pointer set in front of Vec3_Copy 33: then the address is taken twice, but the pointer gets $s0 and pWO
// gets $s1, the other way than in the original. The compiler gives the first saved register to a value that lives in one basic block only, so the original's pointer lived in more than one: there was probably a branch behind line 2732 that
// left no code. Tried: every combination of gTrain and the pointer over seven places, an unread local set from the result of Col_FrustumAABBIntersectFuzzy, the same XEnable in two arms (it stays), empty loops between the statements (as a
// test only), and SoundTrainNoRender, SoundTrainRender and Col_FrustumAABBIntersectFuzzy without a declaration.
// The records say more: the original's pointer has none, so it is a value of the compiler's own and not a local (here pTrain is recorded in $s1). And the bodies of the two early ifs are blocks without variables, with a
// line of their own for the closing brace (2720 and 2730): that is what a call without a prototype leaves, so World.c probably didn't know SoundTrainNoRender. Hiding the prototypes changes no instruction by itself;
// together with five places of the pointer 20 was the best.
// It is the last function of World.c.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "res/inc/res.h"
#include "input/inc/input.h"
#include "x/inc/xsimple_ps2.inl"
#include "maths/inc/maths.h"
#include "maths/inc/plane.h"
#include "camera.h"

/*
================
WorldTrainRender

Draws the train, and lets it be heard. A train whose chunk was unloaded is gone
================
*/
void WorldTrainRender(void)
{
    sWorldObjectEntry *pWO;
    sColAABB aabb;
    sCamera *pCamera = gCameraVar.pCamera;
    sTrain *pTrain = &gTrain;    // our name

    if (!gTrain.bActive) {
        SoundTrainNoRender(&gTrain);
        return;
    }

    pWO = gTrain.pTrain;
    if (gTrain.ppXMT && !ResIsStreamLoaded(gTrain.ppXMT)) {
        gTrain.bActive = false;
        gTrain.fSpeed = 0.0f;
        gTrain.ppXMT = NULL;
        gTrain.pTrain = NULL;
        SoundTrainNoRender(&gTrain);
        return;
    }

    Vec3_Copy(&aabb.pos, (sVec3 *) &pTrain->mat.Wx);
    Vec3_Sub(&aabb.h, &pWO->aabbMax, &pWO->aabbMin);
    Vec3_Scale(&aabb.h, 0.5f);
    Col_FrustumAABBIntersectFuzzy(&pCamera->viewFrust, &aabb);

    XEnable(X_CLIPPING);
    XMatrixMode(X_MODEL);
    XLoadMatrix43(&pTrain->mat);
    XRenderObject((sXMD *) pWO->pObj);
    XDisable(X_CLIPPING);
    SoundTrainRender(pTrain);
}
