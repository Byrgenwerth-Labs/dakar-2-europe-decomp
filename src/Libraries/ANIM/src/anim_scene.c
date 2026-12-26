// anim_scene.c -- plays a scene: fixed objects, animated objects and a camera on rails, with a free camera for looking round

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "maths/inc/qtn.h"
#include "anim/inc/anim_scene.h"

sSceneClass gSceneVar;

/*
================
SceneInit

Prepares the state of the graphics and the free camera for scenes
================
*/
void SceneInit(void)
{
    sSceneClass *pSceneVar = &gSceneVar;

    Mat33_SetIdentity(&pSceneVar->dbgCamMat);
    Vec3_Set(&pSceneVar->dbgCamPos, 0.0f, 0.0f, -20.0f);

    AnimObjInit();

    XDepthMask(true);
    XEnable(X_DEPTH_TEST);
    XEnable(X_CLIPPING);
    XDisable(X_BLEND);
    XDisable(X_CULL_FACE);

    XLight(X_LIGHT0, 1.0f, -1.0f, 0.0f, -1.0f, 255, 0, 255);
    XLight(X_LIGHT1, 0.0f, 0.0f, 0.0f, 0.0f, 25, 25, 25);
    XEnable(X_LIGHTING);
    XEnable(X_LIGHT_0);
    XEnable(X_LIGHT_1);

    XProjection(60.0f, 1.25f, 0.01f, 20000.0f);

    pSceneVar->renderFlags = 10;
    pSceneVar->cameraFlags = 7;
}

/*
================
XG_SceneInit

Prepares only the free camera
================
*/
void XG_SceneInit(void)
{
    sSceneClass *pSceneVar = &gSceneVar;

    Mat33_SetIdentity(&pSceneVar->dbgCamMat);
    Vec3_Set(&pSceneVar->dbgCamPos, 0.0f, 0.0f, -20.0f);

    pSceneVar->renderFlags = 10;
    pSceneVar->cameraFlags = 7;
}

/*
================
SceneTerm

Has nothing to do
================
*/
void SceneTerm(void)
{
}

/*
================
SceneCreate

Makes a scene from a resource
================
*/
sScene *SceneCreate(sSceneRes *pRes, f32 fps)
{
    sScene *pScene = NULL;
    sAnimResList *pAnimList = pRes->pAnimList;
    u32 lp;

    MemBlockAllocLo((memHandle *) &pScene, sizeof(*pScene));
    pScene->pRes = pRes;

    for (lp = 0; lp < pAnimList->numObjects; lp++) {
        AnimConstruct(&pScene->aCtl[lp], pAnimList->pAnimData[lp]->pAnimList->pAnim[0], pAnimList->pAnimData[lp]->pAnimSkel);
    }

    SceneSetFrameRate(pScene, fps);
    pScene->time = 0;

    return pScene;
}

/*
================
SceneFree

Frees a scene
================
*/
void SceneFree(sScene **ppScene)
{
    MemBlockFree((memHandle *) ppScene);
}

/*
================
SceneSetFrameRate

Sets how many frames of a scene are shown in a second
================
*/
void SceneSetFrameRate(sScene *pScene, f32 fps)
{
    sAnimResList *pAnimList = pScene->pRes->pAnimList;
    u32 lp;

    pScene->frameRate = fps;
    pScene->frameLen = 1000.0f / fps;

    for (lp = 0; lp < pAnimList->numObjects; lp++) {
        AnimSetRate(&pScene->aCtl[lp], fps);
    }
}

/*
================
SceneRender

Draws a scene at a time, with its camera
================
*/
void SceneRender(sScene *pScene, tTime t)
{
    u32 lp;
    sStaticList *pStatList;
    sStaticObject *pObject;    // our name
    sAnimResList *pAnimResList;
    sMat33 matI;
    sVec3 vecI;

    pScene->time = t;
    SceneUpdateCamera(pScene, t);

    pStatList = pScene->pRes->pStaticList;

    for (lp = 0; lp < pStatList->numObjects; lp++) {
        XMatrixMode(X_MODEL);
        XLoadIdentity();
        XTranslate(0.0f, 0.0f, 0.0f);
        pObject = &pStatList->object[lp];
        XTranslate(pObject->vec.x, pObject->vec.y, pObject->vec.z);
        XMultMatrix33(&pObject->mat);
        XRenderObject(pObject->pXMD);
    }

    Mat33_SetIdentity(&matI);
    Vec3_Set(&vecI, 0.0f, 0.0f, 0.0f);

    pAnimResList = pScene->pRes->pAnimList;
    for (lp = 0; lp < pAnimResList->numObjects; lp++) {
        AnimObjRender(pAnimResList->pAnimData[lp], &pScene->aCtl[lp], &vecI, &matI, t, NULL);
    }
}

/*
================
SceneRenderAnimObjects

Draws only the animated objects of a scene, at a place
================
*/
void SceneRenderAnimObjects(sScene *pScene, sVec3 *pPos, sMat33 *pMat, tTime t)
{
    sAnimResList *pAnimResList;
    u32 lp;

    pAnimResList = pScene->pRes->pAnimList;
    for (lp = 0; lp < pAnimResList->numObjects; lp++) {
        AnimObjRenderXG(pAnimResList->pAnimData[lp], &pScene->aCtl[lp], pPos, pMat, t, NULL);
    }
}

/*
================
SceneUpdateCamera

Moves the free camera by the first pad, and sets the view: from the camera of the scene if it has one, turned by the free camera, or
else from the free camera. The bits of cameraFlags are 1 the position, 2 the rotation and 4 to draw relative to the camera
================
*/
void SceneUpdateCamera(sScene *pScene, tTime sceneTime)
{
    sMat33 *pCamMat;
    sVec3 *pCamPos;
    sMat33 camMatInv;
    sSceneClass *pSceneVar = &gSceneVar;
    sSceneCameraList *pCamList = pScene->pRes->pCamList;
    sMat33 camMat;
    sVec3 diff;
    sQtn cqout;
    sVec3 *pcvf1;
    sVec3 *pcvf2;
    f32 tween;
    s32 currFrame;
    s32 nextFrame;
    f32 fCurrFrame;
    sVec3 camdelta;
    s8 xAxis;
    s8 yAxis;
    static f32 camz;
    static f32 xang = 0.0f;
    static f32 yang = 0.0f;
    static f32 xacc = 1.0f;
    static f32 yacc = 1.0f;

    InputPadUpdateState();
    xAxis = InputPadGetStick2X(0);
    yAxis = InputPadGetStick2Y(0);

    if (ABS(xAxis) > 40) {
        if (yacc < 4.0f) {
            yacc *= 1.1f;
        }
        yang += yacc * xAxis * 0.0001f;
    } else {
        yacc = 1.0f;
    }
    if (ABS(yAxis) > 40) {
        if (xacc < 4.0f) {
            xacc *= 1.1f;
        }
        xang -= xacc * yAxis * 0.0001f;
    } else {
        xacc = 1.0f;
    }

    Mat33_SetRotXYZFloat(&pSceneVar->dbgCamMat, xang, yang, 0.0f);

    camz = 0.0f;
    if (InputPadIsButtonHeld(0, PAD_DPAD_UP)) {
        camz = 1.02f;
    } else if (InputPadIsButtonHeld(0, PAD_DPAD_DOWN)) {
        camz = 1.02f;    // BUG: the same way as up
    }
    Vec3_Set(&camdelta, pSceneVar->dbgCamMat.Zx, pSceneVar->dbgCamMat.Zy, pSceneVar->dbgCamMat.Zz);
    Vec3_Scale(&camdelta, camz);
    Vec3_AddEq(&pSceneVar->dbgCamPos, &camdelta);

    pCamMat = &pSceneVar->dbgCamMat;
    pCamPos = &pSceneVar->dbgCamPos;

    if (pCamList->numCameras) {
        fCurrFrame = sceneTime / pScene->frameLen;
        currFrame = fCurrFrame;
        currFrame %= pCamList->pCam[0]->numFrames;

        // BUG: currFrame is never numFrames, so behind the last frame nextFrame is one too many, and not 0
        nextFrame = currFrame == pCamList->pCam[0]->numFrames ? 0 : currFrame + 1;

        // BUG: this is a whole number less itself, always 0: the camera jumps from frame to frame, and nextFrame has no effect
        tween = (u32) fCurrFrame % pCamList->pCam[0]->numFrames - (f32) currFrame;

        if (pSceneVar->cameraFlags & 1) {
            pcvf1 = &pCamList->pCam[0]->pFramePos[currFrame];
            pcvf2 = &pCamList->pCam[0]->pFramePos[nextFrame];
            Vec3_Sub(&diff, pcvf1, pcvf2);    // BUG: the wrong way round, but tween is 0
            Vec3_Scale(&diff, tween);
            Vec3_AddEq(&diff, pcvf1);
            pCamPos = &diff;
        }
        if (pSceneVar->cameraFlags & 2) {
            sQtn q1;
            sQtn q2;

            SceneCameraGetQtn(&q1, currFrame, pCamList->pCam[0]);
            SceneCameraGetQtn(&q2, nextFrame, pCamList->pCam[0]);
            Qtn_Slerp(&cqout, &q1, &q2, tween);
            Qtn_ToMat(&camMat, &cqout);
            Mat33_Mul(&camMat, &camMat, &pSceneVar->dbgCamMat);
            pCamMat = &camMat;
        }
    }

    XMatrixMode(X_VIEW);
    XLoadIdentity();
    Mat33_CopyTransp(&camMatInv, pCamMat);
    XMultMatrix33(&camMatInv);
    XTranslate(-pCamPos->x, -pCamPos->y, -pCamPos->z);

    if (pSceneVar->cameraFlags & 4) {
        // draw relative to the camera
        XMatrixMode(X_MODEL);
        XLoadIdentity();
        XTranslate(pCamPos->x, pCamPos->y, pCamPos->z);
    }
}
