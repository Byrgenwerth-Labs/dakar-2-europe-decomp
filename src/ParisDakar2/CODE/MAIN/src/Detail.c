// Detail.c -- models with several levels of detail, and drawing of the transparent ones

#include "common.h"
#include "maths/inc/vecmat.h"

sDetailClass gDetailVar;

/*
================
DetailInit

Sets the field of view that the distances of the levels are meant for. Nothing reads it: DetailScaleDistByFov has the number itself
================
*/
void DetailInit(void)
{
    sDetailClass *pDetailVar = &gDetailVar;    // our name

    pDetailVar->fov = 60.0f;
}

/*
================
DetailScaleDistByFov

Turns the squared distance *pDs of an object into the one at which it would look as large with a field of view of 60 degrees
================
*/
static inline void DetailScaleDistByFov(f32 *pDs, f32 fov)    // our name
{
    f32 tmp;

    // BUG: the size on the screen goes with the tangent of half the angle, as in XReCalcProjMatrices, not with that of the whole one
    tmp = tanf(fov * ONE_DEGREE) / tanf(60.0f * ONE_DEGREE);

    *pDs = *pDs * tmp * tmp;
}

/*
================
DetailXRenderObject

Draws those models of a level of detail that rendMask has. The lowest three bits of flags give the level, counted from 1.
If they are 0, it is the last one, or with 0x10 a new one after the distance from the camera; 8 leaves the field of view out
================
*/
void DetailXRenderObject(sDXMD *pDXMD, u32 flags, u32 rendMask)
{
    s32 lodIdx;
    u32 rendIdx;

    if ((flags & 7) == 0) {
        if (flags & 0x10) {
            u32 i;
            sVec4 vw;    // unused in the original as well: the debug info and the stack frame have it
            sVec3 camPos;
            sCamera *pCamera;
            f32 ds;
            sMat44 m44Model;

            pCamera = gCameraVar.pCamera;
            XMatrixMode(X_MODEL);
            XGetMatrix44(&m44Model);
            camPos = pCamera->pos;
            Vec3_Sub(&camPos, &camPos, (sVec3 *) &m44Model.Wx);
            ds = Vec3_LenSquared(&camPos);

            if (!(flags & 8)) {
                DetailScaleDistByFov(&ds, pCamera->fov);
            }

            pDXMD->currLOD = lodIdx = -1;

            for (i = 0; i < pDXMD->numLods; i++) {
                if (ds < pDXMD->pLOD[i]->maxDist * pDXMD->pLOD[i]->maxDist) {
                    lodIdx = pDXMD->currLOD = i;
                    break;
                }
            }
        } else {
            lodIdx = pDXMD->currLOD;
        }
    } else {
        lodIdx = (flags & 7) - 1;
        if ((u32) lodIdx >= pDXMD->numLods) {
            return;
        }
    }

    if (pDXMD->currLOD != -1) {
        for (rendIdx = 0; rendIdx < 7; rendIdx++) {
            if ((1 << rendIdx) & (rendMask & pDXMD->pLOD[lodIdx]->flags)) {
                XRenderObject(pDXMD->pLOD[lodIdx]->pXMD[rendIdx]);
            }
        }
    }
}

/*
================
DetailAlphaRender

Draws a transparent object, which has waited for its turn; pData is its sAlphaHack
================
*/
void DetailAlphaRender(void *pData)
{
    sAlphaHack *pAlphaHack = (sAlphaHack *) pData;    // our name

    XMatrixMode(X_MODEL);
    XEnable(X_DEPTH_TEST);
    XEnable(X_BLEND);
    XLoadIdentity();
    XLoadMatrix44(&pAlphaHack->modMat);
    XRenderObject(pAlphaHack->pXMD);
}

/*
================
DetailAlphaReset

Forgets the transparent objects of the last frame
================
*/
void DetailAlphaReset(void)
{
    sDetailClass *pDetailVar = &gDetailVar;

    pDetailVar->numAlphaObjects = 0;
}
