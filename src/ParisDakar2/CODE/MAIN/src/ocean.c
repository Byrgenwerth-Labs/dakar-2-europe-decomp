// ocean.c -- the waves that run up a beach: where they are, how they move, and their foam

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

sVec3 gFoamPos = { 0.0f, 3.0f, 3.3f };
sVec3 bt = { -500.0f, -20.0f, 3500.0f };

/*
================
waveFuncSorter

For qsort: the wave with the greater z comes first
================
*/
int waveFuncSorter(void *A, void *B)
{
    sWave *pA = A;    // our name
    sWave *pB = B;    // our name

    if (pA->z < pB->z) {
        return 1;
    }
    if (pA->z > pB->z) {
        return -1;
    }
    return 0;
}

/*
================
WavesDefInit

Makes the waves of one beach: 15 for each 100 units of its width, at random places, their movements spread evenly over one turn
================
*/
void WavesDefInit(sWavesDef *pWavesDef)
{
    s32 numWaves;
    int i;
    f32 animInc;
    f32 anim;

    numWaves = (pWavesDef->maxWidth - pWavesDef->minWidth) * 0.15f;
    MemBlockAllocLo((memHandle *) &pWavesDef->pInternalWaves, sizeof(pWavesDef->pInternalWaves->numWaves) + numWaves * sizeof(sWave));
    pWavesDef->pInternalWaves->numWaves = numWaves;

    anim = 0.0f;
    animInc = 6.283185f / numWaves;
    for (i = 0; i < numWaves; i++) {
        pWavesDef->pInternalWaves->waves[i].pos.x = RandomGetNDRange2(0, pWavesDef->maxWidth - pWavesDef->minWidth) + pWavesDef->minWidth;
        pWavesDef->pInternalWaves->waves[i].pos.y = pWavesDef->beachPos - 75.0f + 28.0f + RandomGetNDRange2(0, 5);
        pWavesDef->pInternalWaves->waves[i].pos.z = pWavesDef->waveFloor;
        pWavesDef->pInternalWaves->waves[i].anim = anim;
        pWavesDef->pInternalWaves->waves[i].scale.x = RandomGetNDRange2(0, 1000) / 750.0f + 1.0f;
        pWavesDef->pInternalWaves->waves[i].scale.y = RandomGetNDRange2(0, 1000) / 4000.0f + 0.25f;
        pWavesDef->pInternalWaves->waves[i].scale.z = 1.0f;
        pWavesDef->pInternalWaves->waves[i].foam = -1;
        pWavesDef->pInternalWaves->waves[i].needFoam = 1;
        anim += animInc;
    }
}

/*
================
WavesDefTerm

Frees the waves of one beach
================
*/
void WavesDefTerm(sWavesDef *pWavesDef)
{
    if (pWavesDef->pInternalWaves) {
        MemBlockFree((memHandle *) &pWavesDef->pInternalWaves);
    }
}

/*
================
WavesDefUpdate

Moves the waves of one beach on by a step, whatever the time, and works out how far each is from the camera
================
*/
void WavesDefUpdate(sWavesDef *pWavesDef)
{
    int i;
    sMat43 viewMat;
    sVec3 pos;

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);

    for (i = 0; i < pWavesDef->pInternalWaves->numWaves; i++) {
        pWavesDef->pInternalWaves->waves[i].anim += 0.006f;
        if (pWavesDef->pInternalWaves->waves[i].anim > 6.28318f) {
            pWavesDef->pInternalWaves->waves[i].anim -= 6.28318f;
            pWavesDef->pInternalWaves->waves[i].needFoam = 1;
        }
        pWavesDef->pInternalWaves->waves[i].s = sinf(pWavesDef->pInternalWaves->waves[i].anim);
        pWavesDef->pInternalWaves->waves[i].c = cosf(pWavesDef->pInternalWaves->waves[i].anim);
        pWavesDef->pInternalWaves->waves[i].movement = -(-24.0f + pWavesDef->pInternalWaves->waves[i].s * 15.0f);
        Vec3_Copy(&pos, &pWavesDef->pInternalWaves->waves[i].pos);
        pos.y += pWavesDef->pInternalWaves->waves[i].movement;
        Vec3_MulMat43(&pos, &pos, &pWavesDef->mat);
        Vec3_MulMat43(&pos, &pos, &viewMat);
        pWavesDef->pInternalWaves->waves[i].z = pos.z;
    }
}

/*
================
WavesDefRender1

Would draw a beach's waves in the first pass. It does nothing in this game
================
*/
void WavesDefRender1(sWaves *pWaves, sWavesDef *pWavesDef)
{
    sVec3 scale;    // unused in the original as well: the debug info and the stack frame have it
}

/*
================
WavesDefRender2

Draws the foam of one beach's waves, as far as they are between 50 units behind the camera and 150 in front of it. It is there while the sine of a
wave's movement is below 0, and strongest at its lowest point
================
*/
void WavesDefRender2(sWaves *pWaves, sWavesDef *pWavesDef)
{
    int i;
    sVec3 scale;
    f32 s;
    f32 c;
    f32 m;
    f32 foam;

    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XTranslate(pWavesDef->mat.Wx, pWavesDef->mat.Wy, pWavesDef->mat.Wz);
    XMultMatrix33((sMat33 *) &pWavesDef->mat);
    XEnable(X_CLIPPING);
    XDepthMask(false);

    for (i = 0; i < pWavesDef->pInternalWaves->numWaves; i++) {
        if (pWavesDef->pInternalWaves->waves[i].z < -50.0f || pWavesDef->pInternalWaves->waves[i].z > 150.0f) {
            continue;
        }
        s = pWavesDef->pInternalWaves->waves[i].s;
        c = pWavesDef->pInternalWaves->waves[i].c;
        scale.x = pWavesDef->pInternalWaves->waves[i].scale.x;
        scale.y = pWavesDef->pInternalWaves->waves[i].scale.z;
        scale.z = pWavesDef->pInternalWaves->waves[i].scale.y;
        scale.z *= (1.0f - c) * 2.0f;
        scale.y *= 0.5f * (-s * 1.25f + 1.0f);
        m = pWavesDef->pInternalWaves->waves[i].movement;
        foam = MIN(s, 0.0f);
        foam *= foam;
        foam *= foam;

        XMatrixMode(X_MODEL);
        XPushMatrix();
        XTranslate(pWavesDef->pInternalWaves->waves[i].pos.x, pWavesDef->pInternalWaves->waves[i].pos.y + m,
                pWavesDef->pInternalWaves->waves[i].pos.z + 0.5f);
        XScale(scale.x * 0.5f, scale.y * 0.5f, scale.z * 0.5f);
        if (foam > 0.02f) {
            XAdditiveAmount(foam * 90.0f);
            XRenderObject(pWaves->pWaveWash);
        }
        XPopMatrix();
    }

    XDepthMask(true);
    XLoadIdentity();
    XAdditiveAmount(255);
}

/*
================
WavesInit

Makes the waves of all beaches of a level
================
*/
void WavesInit(sWaves *pWaves)
{
    s32 i;

    for (i = 0; i < pWaves->numWaves; i++) {
        WavesDefInit(&pWaves->wavesDef[i]);
    }
}

/*
================
WavesTerm

Frees them
================
*/
void WavesTerm(sWaves *pWaves)
{
    s32 i;

    for (i = 0; i < pWaves->numWaves; i++) {
        WavesDefTerm(&pWaves->wavesDef[i]);
    }
}

/*
================
WavesUpdate

Moves them on
================
*/
void WavesUpdate(sWaves *pWaves)
{
    s32 i;

    for (i = 0; i < pWaves->numWaves; i++) {
        WavesDefUpdate(&pWaves->wavesDef[i]);
    }
}

/*
================
WavesRenderFirstPass

The first of two passes, which draws nothing: WavesDefRender1 is empty
================
*/
void WavesRenderFirstPass(sWaves *pWaves)
{
    s32 i;

    for (i = 0; i < pWaves->numWaves; i++) {
        WavesDefRender1(pWaves, &pWaves->wavesDef[i]);
    }
}

/*
================
WavesRenderSecondPass

The second pass: the foam
================
*/
void WavesRenderSecondPass(sWaves *pWaves)
{
    s32 i;

    for (i = 0; i < pWaves->numWaves; i++) {
        WavesDefRender2(pWaves, &pWaves->wavesDef[i]);
    }
}
