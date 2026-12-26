// Camera.c -- the players' cameras: behind the vehicle, in it, beside the track, in the helicopter, along an animation, free ones, and their fades

// RULE-EXCEPTION: R25, the original called DbgEnter2DMode without a prototype: CameraHeliRenderSpline2d takes an int for its result, though it
// returns a float. functions.h has it, so it gets another name while the headers are read
#define DbgEnter2DMode DbgEnter2DMode_with_prototype
#include "common.h"
#undef DbgEnter2DMode
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"
#include "anim/inc/anim_scene.h"
#include "input/inc/input.h"
#include "snd/inc/snd.h"
#include "x/inc/xsimple_ps2.inl"
#include "camera.h"
#include "skeleton.h"

f32 CAMERA_DEFAULT_CHASE_POS_LERP = 0.1f;
f32 CAMERA_DEFAULT_CHASE_ANGLE_LERP = 0.1f;
s32 gHeliDebug = 0;
char *gpCameraNames[] = {
    "Bonnet", "Driver", "Close", "Low", "High", "Free", "Free Physics", "Track Cameras", "Vehicle - vehicle",
    "Heli", "Spline", "Debug Top", "Anim"
};
eCameraMode gCameraModes[] = {
    CAMERA_MODE_CHASE_LOW, CAMERA_MODE_CHASE_CLOSE, CAMERA_MODE_CHASE_HIGH, CAMERA_MODE_DRIVER, CAMERA_MODE_FREE,
    CAMERA_MODE_FREE_LOOKAT
};
eCameraMode gCameraReplayModes[] = {
    CAMERA_MODE_DRIVER, CAMERA_MODE_CHASE_CLOSE, CAMERA_MODE_TRACK, CAMERA_MODE_HELI, CAMERA_MODE_FREE,
    CAMERA_MODE_FREE_LOOKAT
};
u32 gVersionModeCount[2][2] = {
    { 4, 4 },
    { 6, 6 }
};
sCameraViewPort gSplitScreensH[] = {
    { 0, 0, 640, 255, 0, 64, { 0, 0, 0, 0, 0, 0 } },
    { 0, 257, 640, 253, 0, -64, { 0, 0, 0, 0, 0, 0 } }
};
sCameraViewPort gSplitScreensV[] = {
    { 0, 0, 319, 510, -160, 0, { 0, 0, 0, 0, 0, 0 } },
    { 321, 0, 319, 510, 160, 0, { 0, 0, 0, 0, 0, 0 } }
};
sCameraViewPort gCameraViewPorts[] = {
    { 0, 0, 640, 510, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 0, 0, 640, 255, 0, -128, { 0, 0, 0, 0, 0, 0 } },
    { 0, 256, 640, 510, 0, 128, { 0, 0, 0, 0, 0, 0 } },
    { 0, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 100, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 200, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 0, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 200, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 300, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 400, 0, 100, 100, 0, 0, { 0, 0, 0, 0, 0, 0 } },
    { 0, 0, 320, 256, -160, -64, { 0, 0, 0, 0, 0, 0 } }
};
f32 gCameraRotateSpeed = 25.0f;
f32 gCameraAnalogRotateSensitivity = 1.3f;
f32 gFOVDelta = 182.0f;
f32 gFOVBase = 70.0f;
f32 gFOVSpeedVar = 10.0f;
f32 gCameraLowScale = 1.0f;
f32 gCameraMidScale = 2.0f;
f32 gCameraHighScale = 7.0f;
f32 gMoveDelta = 0.04f;
f32 gStrafeDelta = 0.02f;
s32 gAccelFrames = 10;
s32 gMoveFrames = 0;
s32 gStrafeFrames = 0;
s32 gSpinFrames = 0;
s32 gTiltFrames = 0;
f32 gCameraTrackFovMin = 20.0f;
f32 gCameraTrackFovMax = 80.0f;
f32 gCameraTrackFillFactor = 10.0f;
f32 gCameraHeliMaxSpeed = 1.0f;
f32 gCameraHeliMaxAcceleration = 1.0f;
f32 gCameraHeliMaxRotation = 1.0f;
f32 gCameraHeliHeight = 10.0f;
f32 gCameraHeliLag = 3.0f;
f32 gCameraHeliSampleTime = 1.0f;
sVec3 gCameraHeliOffsets[] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f }
};
f32 gDefaultFOV = 60.0f;
sShakeyCam gShakeyCam[1] = { { 0.2f, 2.0f, 2.0f, 1e-09f, 0.001f, 0.0001f, 0, 10000 } };
f32 gReverseSpeed = 5.0f;
u32 gReverseRotationPeriod = 400000;
u32 gCameraCountDown = 50;
f32 gfTrackSlerp = 0.875f;
f32 gCheck1 = 0.5f;
f32 gChaseMaxAng2Horiz = 0.3f;
f32 gChaseMinAng2Horiz = -0.3f;
f32 gTestMaxSphereDist = 1.0f;
f32 gTestSphereClamp = 1.0f;

sCameraClass gCameraVar;
sPartSysClass gPSys;
struct _sReplayParams gReplayParams;
s32 gCameraWorldCol;
sVec2 gSplineStart;

/*
================
CameraGetIdxFromMode

The place of a mode in gCameraModes, or 0 if it isn't there
================
*/
s32 CameraGetIdxFromMode(eCameraMode mode)
{
    s32 i;

    for (i = 0; i < sizeof(gCameraModes) / sizeof(gCameraModes[0]); i++) {
        if (gCameraModes[i] == mode) {
            return i;
        }
    }

    return 0;
}

/*
================
CameraTrackCamTest

Whether a point is between the three pairs of planes around the place that a camera beside the track is in charge of
================
*/
static inline bool CameraTrackCamTest(sCameraTrigger *pTC, sVec3 *pP)    // our name
{
    f32 dp0, dp1, dp2;
    bool retval;

    dp0 = Vec3_Dot(&pTC->planes[0].p1.n, pP);
    dp1 = Vec3_Dot(&pTC->planes[1].p1.n, pP);
    dp2 = Vec3_Dot(&pTC->planes[2].p1.n, pP);

    retval = pTC->planes[0].p1.d + dp0 > 0.0f && pTC->planes[0].d2 - dp0 > 0.0f && pTC->planes[1].p1.d + dp1 > 0.0f
            && pTC->planes[1].d2 - dp1 > 0.0f && pTC->planes[2].p1.d + dp2 > 0.0f && pTC->planes[2].d2 - dp2 > 0.0f;

    if (gCamTrackTTY) {
        printf("TrackCam %i mask = ", pTC->tag);
        if (pTC->planes[0].p1.d + dp0 > 0.0f) { printf("1"); } else { printf("0"); }
        if (pTC->planes[0].d2 - dp0 > 0.0f) { printf("1"); } else { printf("0"); }
        if (pTC->planes[1].p1.d + dp1 > 0.0f) { printf("1"); } else { printf("0"); }
        if (pTC->planes[1].d2 - dp1 > 0.0f) { printf("1"); } else { printf("0"); }
        if (pTC->planes[2].p1.d + dp2 > 0.0f) { printf("1"); } else { printf("0"); }
        if (pTC->planes[2].d2 - dp2 > 0.0f) { printf("1"); } else { printf("0"); }

        if (retval) { printf(" TRUE\n"); } else { printf(" FALSE\n"); }
    }

    return retval;
}

/*
================
CameraInit

Prepares the cameras when the game starts
================
*/
void CameraInit(void)
{
    sCameraClass *pCameraVar = &gCameraVar;

    pCameraVar->renderTrackCams = true;
    pCameraVar->pCamera = pCameraVar->camera;
    pCameraVar->pCamera->replayCon = CAMERA_REPLAY_CYCLE;

    CameraSetVersion(CAMERA_VERSION_RELEASE);
}

/*
================
CameraTerm

Does nothing
================
*/
void CameraTerm(void)
{
}

/*
================
CameraTwoPlayerOrientation

Splits the screen for two players: one above the other, or side by side when orientation is 0
================
*/
void CameraTwoPlayerOrientation(s32 orientation)
{
    if (orientation) {
        gCameraViewPorts[1] = gSplitScreensH[0];
        gCameraViewPorts[2] = gSplitScreensH[1];
    } else {
        gCameraViewPorts[1] = gSplitScreensV[0];
        gCameraViewPorts[2] = gSplitScreensV[1];
    }

    // the tables are for a picture 640 wide
    if (XGetInteger(X_INTEGER_WIDTH) == 512) {
        gCameraViewPorts[1].dx = (gCameraViewPorts[1].dx + 0.5f) * (512.0f / 640.0f);
        gCameraViewPorts[1].x = (gCameraViewPorts[1].x + 0.5f) * (512.0f / 640.0f);
        gCameraViewPorts[1].offx = (gCameraViewPorts[1].offx + 0.5f) * (512.0f / 640.0f);
        gCameraViewPorts[2].dx = (gCameraViewPorts[2].dx + 0.5f) * (512.0f / 640.0f);
        gCameraViewPorts[2].x = (gCameraViewPorts[2].x + 0.5f) * (512.0f / 640.0f);
        gCameraViewPorts[2].offx = (gCameraViewPorts[2].offx + 0.5f) * (512.0f / 640.0f);
    }
}

/*
================
CameraLvlInit

Prepares the cameras for a level: one for each player, and one more that follows the first vehicle in replays. The intro has only one player's
================
*/
void CameraLvlInit(sCamLvlRes *pCamLvlRes, eGameMode gameMode)
{
    u32 i;
    sCameraClass *pCameraVar = &gCameraVar;
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sCamera *pCam;
    s32 numCameras = 0;
    s32 vps;
    s32 cIdx;

    if (gGameVar.mode == GAME_MODE_INTRO) {
        numCameras = 1;
    } else {
        for (i = 0; i < pVehicleVar->numPlayerVehicles; i++) {
            if (pVehicleVar->Vehicle[i].controlMode == VEHICLE_CONTROL_PLAYER) {
                numCameras++;
            }
        }
    }

    // the first of the view ports for this number of players
    vps = numCameras * (numCameras - 1) / 2;
    pCameraVar->numCamerasActive = numCameras;

    cIdx = 0;
    for (i = 0; i < numCameras; i++) {
        if (pVehicleVar->Vehicle[i].controlMode == VEHICLE_CONTROL_PLAYER) {
            sVehicle *pVeh = &pVehicleVar->Vehicle[i];    // our name

            pCam = &pCameraVar->camera[cIdx];
            pCam->num = cIdx;
            pCam->pViewPort = &gCameraViewPorts[vps + cIdx];
            CameraAttachToVehicle(pCam, pVeh);
            CameraInitCamera(pCam);

            CameraSetMode(pCam, CAMERA_MODE_CHASE_CLOSE, pVeh, NULL);
            pCam->camIdx = 1;
            pCam->camGameMode = gameMode;
            pCam->replayCon = CAMERA_REPLAY_RANDOM;
            cIdx++;
        }
    }

    pCam = &pCameraVar->camera[cIdx];
    pCam->num = cIdx;
    pCam->pViewPort = &gCameraViewPorts[10];
    CameraAttachToVehicle(pCam, &pVehicleVar->Vehicle[0]);
    CameraInitCamera(pCam);
    CameraSetMode(pCam, CAMERA_MODE_CHASE_CLOSE, &pVehicleVar->Vehicle[0], NULL);
    pCam->camGameMode = GAME_MODE_REPLAY;
    pCam->replayCon = CAMERA_REPLAY_RANDOM;
    pCam->fDoll = -2.0f;

    pCameraVar->pCamera = pCameraVar->camera;
    pCameraVar->pCamLvlRes = pCamLvlRes;
    pCameraVar->pTrackCam = NULL;
    if (pCamLvlRes->pTCList) {
        pCameraVar->pTrackCam = pCamLvlRes->pTCList;
    }

    CameraHeliLvlInit(pCameraVar->pCamLvlRes->pHeliSpline, pCameraVar->pCamLvlRes->pHeliRes);
}

/*
================
CameraLvlTerm

Frees the helicopter at the end of a level
================
*/
void CameraLvlTerm(void)
{
    s32 i;
    sCameraClass *pCameraVar = &gCameraVar;

    // goes through the cameras and does nothing with them
    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
    }

    CameraHeliLvlTerm();
}

/*
================
CameraSetLvlStartupMode

Sets the cameras' first modes in a level, while the picture comes up from black: the flight of an intro, the animation of a start or the replay's
cameras
================
*/
void CameraSetLvlStartupMode(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;
    s32 cam;
    sVehicle *pVeh;
    sChaseParams *pCp;

    CameraFadeSet(gCameraVar.pCamera, 0, 0, 0, 255);

    if (gGameVar.mode == GAME_MODE_INTRO) {
        if (gLevelVar.pLevelRes->pCamLvlRes->pIntroCam) {
            CameraSetMode(gCameraVar.pCamera, CAMERA_MODE_ANIM, gCameraVar.pCamera->target.pData, NULL);
            CameraAttachAnim(gCameraVar.pCamera, gLevelVar.pLevelRes->pCamLvlRes->pIntroCam, 30.0f, 0, CameraFinishIntro, 0, NULL, NULL);
        } else {
            CameraSetMode(gCameraVar.pCamera, CAMERA_MODE_CHASE_CLOSE, gCameraVar.pCamera->target.pData, NULL);
        }

        CameraFade(gCameraVar.pCamera, 1.0f, 0, 0, 0, 0);
        // BUG: also without a pIntroCam, whose numFrames is read here
        CameraAnimAddTrigger(gCameraVar.pCamera, gLevelVar.pLevelRes->pCamLvlRes->pIntroCam->numFrames - 75, CameraFadeToBlack);
    } else if (gGameVar.mode == GAME_MODE_RACE) {
        if (gLevelVar.pLevelRes->pCamLvlRes->pStartCam) {
            // BUG: asks for the view of pCamera's player each time, not for that of camera[cam]'s
            for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
                s32 mode = gFrontEndVar.gameData.defaultView[pCamera->num];
                s32 chase_param_idx;

                if (mode == CAMERA_MODE_CHASE_CLOSE) {
                    chase_param_idx = 0;
                } else if (mode == CAMERA_MODE_CHASE_LOW) {
                    chase_param_idx = 1;
                } else if (mode == CAMERA_MODE_CHASE_HIGH) {
                    chase_param_idx = 2;
                } else {
                    chase_param_idx = 1;
                }

                pVeh = pCameraVar->camera[cam].target.pData;
                pCp = &pVeh->pVehRes->pVehCameraParams->chaseParams[chase_param_idx];
                CameraSetMode(&pCameraVar->camera[cam], CAMERA_MODE_ANIM, pVeh, NULL);
                CameraAttachAnim(&pCameraVar->camera[cam], gLevelVar.pLevelRes->pCamLvlRes->pStartCam, 30.0f, 0,
                        CameraExit321Mode, 30, pVeh, pCp);
                CameraFade(&pCameraVar->camera[cam], 1.5f, 0, 0, 0, 0);
            }
        }
    } else if (gGameVar.mode == GAME_MODE_REPLAY) {
        for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
            CameraReplayCamSelect(&pCameraVar->camera[cam]);
            CameraFade(&pCameraVar->camera[cam], 1.5f, 0, 0, 0, 0);
        }
    } else {
        gCameraVar.pCamera->camIdx = 1;
        CameraSetMode(gCameraVar.pCamera, CAMERA_MODE_CHASE_CLOSE, gCameraVar.pCamera->target.pData, NULL);
    }
}

/*
================
CameraInitCamera

Sets a camera back to the origin, without a target and with nothing under way
================
*/
void CameraInitCamera(sCamera *pCamera)
{
    pCamera->target.type = -1;
    pCamera->fov = gDefaultFOV;
    Mat33_SetIdentity(&pCamera->mat);
    Vec3_Set(&pCamera->pos, 0.0f, 0.0f, 0.0f);
    pCamera->viewAngle = pCamera->fov * (65536.0f / 360.0f);
    pCamera->bModeChange = false;
    pCamera->chaseYRotatation = 0.0f;
    pCamera->pActTrackCam = NULL;
    pCamera->camIdx = 1;
    pCamera->arialFollow = 0;
    pCamera->reverseFlag = 0;
    pCamera->chaseReversing = 0;
    pCamera->pRevLerp = NULL;
    pCamera->tRepModeExp = 0;
    pCamera->fChaseOffsetXRot = 0.0f;
    pCamera->fChaseOffsetScale = 1.0f;
    pCamera->tLastCollMod = 0;
    pCamera->animCamCtrl.numTrig = 0;
    pCamera->fDoll = 0.0f;
    CameraInitLerp(pCamera);
    pCamera->bLookBack = false;
    pCamera->chaseCollisionPos = 0;
    memset(&pCamera->sChase, 0, sizeof(pCamera->sChase));
}

/*
================
CameraCommonFunctionality

Works out which way the target points: to the side, and up or down, the latter smoothed over 64 frames
================
*/
void CameraCommonFunctionality(sCamera *pCamera)
{
    f32 theta, phi;
    sMat33 *pVehMat;

    pVehMat = pCamera->target.pMat;

    theta = atan2f(pVehMat->Zx, pVehMat->Zz);
    phi = -asinf(pVehMat->Zy);

    phi = MIN(gChaseMaxAng2Horiz, phi);
    phi = MAX(gChaseMinAng2Horiz, phi);

    pCamera->sChase.fPhiSmoothSum += phi;
    pCamera->sChase.fPhiSmoothTable[pCamera->sChase.chaseFrame & 63] = phi;
    if (pCamera->sChase.chaseFrame >= 64) {
        pCamera->sChase.fPhiSmoothSum -= pCamera->sChase.fPhiSmoothTable[(pCamera->sChase.chaseFrame + 1) & 63];
    }

    pCamera->sChase.chaseFrame++;
    if ((s32) pCamera->sChase.chaseFrame < 0) {
        pCamera->sChase.chaseFrame = 64;
    }

    pCamera->sChase.fPhiSmooth = pCamera->sChase.fPhiSmoothSum / 64.0f;

    Mat33_SetRotYFloat(&pCamera->sChase.mVehTheta, theta);
    Mat33_SetRotXFloat(&pCamera->sChase.mVehPhi, pCamera->sChase.fPhiSmooth);
    Mat33_Mul(&pCamera->sChase.mVehThetaPhi, &pCamera->sChase.mVehPhi, &pCamera->sChase.mVehTheta);
}

/*
================
CameraSetMode

Gives a camera another mode, with the field of view and the function of it. pVehicle is the vehicle that it follows. For the modes behind the vehicle
pData can point to a number that is 0 when the camera shall move there from where it is, instead of starting there
================
*/
void CameraSetMode(sCamera *pCamera, s32 mode, sVehicle *pVehicle, void *pData)
{
    s32 fixedIdx;
    s32 chaseInit = true;

    pCamera->prevMode = pCamera->mode;

    switch (mode) {
    case CAMERA_MODE_ANIM:
        pCamera->fov = 60.0f;
        pCamera->pFnCameraMode = CameraModeAnim;
        CameraUpdateProjMat(pCamera);
        break;

    case CAMERA_MODE_BONNET:
    case CAMERA_MODE_VEH2VEH:
        if (pCamera->bLookBack) {
            fixedIdx = 2;
        } else {
            fixedIdx = 0;
        }

        pCamera->fov = pVehicle->pCameraParams->fixedParams[fixedIdx].fov;
        memcpy(&pCamera->fixedParams, &pVehicle->pCameraParams->fixedParams[fixedIdx], sizeof(pCamera->fixedParams));
        if (pCamera->bLookBack) {
            pCamera->fixedParams.bonCamAngs.y = PI;
        }
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeBonnet;
        pVehicle->renderFlag = false;
        CameraAttachToVehicle(pCamera, pVehicle);
        break;

    case CAMERA_MODE_DRIVER:
        if (pCamera->bLookBack) {
            fixedIdx = 2;
        } else {
            fixedIdx = 1;
        }

        pCamera->fov = pVehicle->pCameraParams->fixedParams[fixedIdx].fov;
        memcpy(&pCamera->fixedParams, &pVehicle->pCameraParams->fixedParams[fixedIdx], sizeof(pCamera->fixedParams));
        if (pCamera->bLookBack) {
            pCamera->fixedParams.bonCamAngs.y = PI;
        }
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeBonnet;
        pVehicle->renderFlag = false;
        CameraAttachToVehicle(pCamera, pVehicle);
        break;

    case CAMERA_MODE_CHASE_CLOSE:
        pCamera->fov = pVehicle->pCameraParams->chaseParams[0].fov;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeChase;
        CameraAttachToVehicle(pCamera, pVehicle);
        pCamera->chaseOffset = pCamera->pCameraParams->chaseParams[0].vehicleChaseOffset;
        pCamera->chaseLookAt = pCamera->pCameraParams->chaseParams[0].vehicleLookatOffset;
        pCamera->angleSlerpFactor = pCamera->pCameraParams->chaseParams[0].chaseSlerpFac;
        pCamera->posLerpFactor = pCamera->pCameraParams->chaseParams[0].chaseLerpFac;
        pVehicle->renderFlag = true;

        if (pCamera->bLookBack) {
            pCamera->chaseOffset.x = -pCamera->chaseOffset.x;
            pCamera->chaseOffset.z = -pCamera->chaseOffset.z;
        }
        if (pData) {
            chaseInit = *(s32 *) pData;
        }
        if (chaseInit) {
            CameraModeChaseInit(pCamera);
        }
        break;

    case CAMERA_MODE_CHASE_LOW:
        pCamera->fov = pVehicle->pCameraParams->chaseParams[1].fov;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeChase;
        CameraAttachToVehicle(pCamera, pVehicle);
        pCamera->chaseOffset = pCamera->pCameraParams->chaseParams[1].vehicleChaseOffset;
        pCamera->chaseLookAt = pCamera->pCameraParams->chaseParams[1].vehicleLookatOffset;
        pCamera->angleSlerpFactor = pCamera->pCameraParams->chaseParams[1].chaseSlerpFac;
        pCamera->posLerpFactor = pCamera->pCameraParams->chaseParams[1].chaseLerpFac;
        pVehicle->renderFlag = true;

        if (pCamera->bLookBack) {
            pCamera->chaseOffset.x = -pCamera->chaseOffset.x;
            pCamera->chaseOffset.z = -pCamera->chaseOffset.z;
        }
        if (pData) {
            chaseInit = *(s32 *) pData;
        }
        if (chaseInit) {
            CameraModeChaseInit(pCamera);
        }
        break;

    case CAMERA_MODE_CHASE_HIGH:
        pCamera->fov = pVehicle->pCameraParams->chaseParams[2].fov;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeChase;
        CameraAttachToVehicle(pCamera, pVehicle);
        pCamera->chaseOffset = pCamera->pCameraParams->chaseParams[2].vehicleChaseOffset;
        pCamera->chaseLookAt = pCamera->pCameraParams->chaseParams[2].vehicleLookatOffset;
        pCamera->angleSlerpFactor = pCamera->pCameraParams->chaseParams[2].chaseSlerpFac;
        pCamera->posLerpFactor = pCamera->pCameraParams->chaseParams[2].chaseLerpFac;
        pVehicle->renderFlag = true;

        if (pCamera->bLookBack) {
            pCamera->chaseOffset.x = -pCamera->chaseOffset.x;
            pCamera->chaseOffset.z = -pCamera->chaseOffset.z;
        }
        if (pData) {
            chaseInit = *(s32 *) pData;
        }
        if (chaseInit) {
            CameraModeChaseInit(pCamera);
        }
        break;

    case CAMERA_MODE_HELI:
        pCamera->fov = gDefaultFOV;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeHeli;
        CameraLookAt(pCamera, &pVehicle->vehPhysics.Body.vPosition);
        CameraAttachToVehicle(pCamera, pVehicle);
        if (pCamera->prevMode != mode) {
            CameraModeHeliInit(pCamera);
        }
        pVehicle->renderFlag = true;
        break;

    case CAMERA_MODE_TRACK:
        pCamera->fov = gDefaultFOV;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeTrack;
        pVehicle->renderFlag = true;
        pCamera->trackCamAnimTime = 0;
        CameraAttachToVehicle(pCamera, pVehicle);
        CameraModeTrackInit(pCamera, gGameVar.gameTickTimeMS);
        break;

    case CAMERA_MODE_FREE:
        pCamera->fov = gDefaultFOV;
        CameraSetFree(pCamera);
        break;

    case CAMERA_MODE_FREE_LOOKAT:
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        CameraAttachToVehicle(pCamera, pVehicle);
        pVehicle->renderFlag = true;
        CameraSetFreeLookAt(pCamera);
        break;

    case CAMERA_MODE_DEBUG_TOP:
        pCamera->fov = gDefaultFOV;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeDebugTop;
        CameraAttachToVehicle(pCamera, pVehicle);
        break;

    case CAMERA_MODE_BIKE_FALL:
        pCamera->fov = gDefaultFOV;
        pCamera->target.type = CAMERA_TARGET_VEHICLE;
        pCamera->pFnCameraMode = CameraModeBikeFall;
        Qtn_FromMat(&pCamera->qtn, &pCamera->mat);

        // thrown off against the way the camera moved, no faster than 10
        pCamera->vel_Sim.x = -pCamera->vel.y;    // BUG: x from y
        pCamera->vel_Sim.z = -pCamera->vel.z;
        {
            f32 len_sq;
            f32 len_sq_max;

            len_sq_max = 100.0f;
            len_sq = pCamera->vel_Sim.x * pCamera->vel_Sim.x + pCamera->vel_Sim.z * pCamera->vel_Sim.z;
            // BUG: this lacks the square root, so the faster the camera was, the slower it goes on
            if (len_sq > len_sq_max) {
                pCamera->vel_Sim.x *= len_sq_max / len_sq;
                pCamera->vel_Sim.z *= len_sq_max / len_sq;
            }
        }
        pCamera->vel_Sim.y = 5.0f;
        break;
    }

    pCamera->mode = mode;
}

/*
================
CameraNextMode

The next of the modes that a player may choose. In a race it is remembered as the player's view, but not while the camera shows a fall
================
*/
void CameraNextMode(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;
    s32 idx = pCamera->camIdx;

    if (idx++ >= gVersionModeCount[pCameraVar->version][0] - 1) {
        idx = 0;
    }
    pCamera->camIdx = idx;
    CameraSetMode(pCamera, gCameraModes[idx], pCamera->target.pData, NULL);

    if (gGameVar.mode == GAME_MODE_RACE && pCamera->mode != CAMERA_MODE_BIKE_FALL) {
        gFrontEndVar.gameData.defaultView[pCamera->num] = pCamera->mode;
    }

    gCameraCountDown = 30;
}

/*
================
CameraPrevMode

The previous of the modes that a player may choose. In a race it is remembered as the player's view
================
*/
void CameraPrevMode(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;
    s32 idx = pCamera->camIdx;

    if (idx-- <= 0) {
        idx = gVersionModeCount[pCameraVar->version][0] - 1;
    }
    pCamera->camIdx = idx;
    CameraSetMode(pCamera, gCameraModes[idx], pCamera->target.pData, NULL);

    if (gGameVar.mode == GAME_MODE_RACE) {
        gFrontEndVar.gameData.defaultView[pCamera->num] = pCamera->mode;
    }

    gCameraCountDown = 30;
}

/*
================
CameraNextReplayMode

The next of the replay's modes
================
*/
void CameraNextReplayMode(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;
    s32 idx = pCamera->camIdx;

    if (idx++ >= gVersionModeCount[pCameraVar->version][1] - 1) {
        idx = 0;
    }
    pCamera->camIdx = idx;
    CameraSetMode(pCamera, gCameraReplayModes[idx], pCamera->target.pData, NULL);

    gCameraCountDown = 30;
}

/*
================
CameraPrevReplayMode

The previous of the replay's modes
================
*/
void CameraPrevReplayMode(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;
    s32 idx = pCamera->camIdx;

    if (idx-- <= 0) {
        idx = gVersionModeCount[pCameraVar->version][1] - 1;
    }
    pCamera->camIdx = idx;
    CameraSetMode(pCamera, gCameraReplayModes[idx], pCamera->target.pData, NULL);

    gCameraCountDown = 30;
}

/*
================
CameraSetFree

Lets a player fly the camera
================
*/
void CameraSetFree(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_FREE;
    pCamera->pFnCameraMode = CameraModeFree;

    Qtn_ToEuler(&pCamera->angles.x, &pCamera->angles.y, &pCamera->angles.z, &pCamera->qtn);
    if (Math_AlmostEq(Math_Fabs(pCamera->angles.z), PI)) {
        pCamera->angles.x = PI - pCamera->angles.x;
        pCamera->angles.y = PI - pCamera->angles.y;
        pCamera->angles.z = 0.0f;
    }
}

/*
================
CameraSetFreeLookAt

Leaves a camera where it is and turns it to its target
================
*/
void CameraSetFreeLookAt(sCamera *pCamera)
{
    pCamera->mode = CAMERA_MODE_FREE_LOOKAT;
    pCamera->pFnCameraMode = CameraModeFreeLookAt;
}

/*
================
CameraAttachAnim

Lets a camera move along an animation. pFnExit is called at its end. framesToFinal + 5 frames before the end the camera starts to take the zoom of
pChaseParams
================
*/
void CameraAttachAnim(sCamera *pCamera, struct _sSceneCamera *pAnimCam, f32 frameRate, tTime tStart, fnCameraMode *pFnExit, s32 framesToFinal,
        sVehicle *pVeh, sChaseParams *pChaseParams)
{
    sCameraAnimCtrl *pAnimCtrl;

    pAnimCtrl = &pCamera->animCamCtrl;

    memset(pAnimCtrl, 0, sizeof(*pAnimCtrl));

    pAnimCtrl->frameRate = frameRate;
    pAnimCtrl->pAnimCam = pAnimCam;

    pAnimCtrl->fIdx = 0;

    pAnimCtrl->frameLen = 1000.0f / frameRate;
    pAnimCtrl->tStart = tStart;

    pAnimCtrl->pFnCamExit = pFnExit;

    if (pVeh && pChaseParams) {
        pAnimCtrl->pVeh = pVeh;
        pAnimCtrl->pChaseParams = pChaseParams;
    } else {
        pAnimCtrl->pVeh = NULL;
        pAnimCtrl->pChaseParams = NULL;
    }

    if (framesToFinal > 0) {
        pAnimCtrl->exitLerpStart = pAnimCtrl->pAnimCam->numFrames - framesToFinal - 5;

        pAnimCtrl->pvFinalPos = &pAnimCam->pFramePos[pAnimCam->numFrames - 1];
        SceneCameraGetQtn(&pAnimCtrl->qFinalQ, pAnimCam->numFrames - 1, pAnimCam);
    } else {
        pAnimCtrl->exitLerpStart = -1;
    }
}

/*
================
CameraAttachToVehicle

Makes a vehicle the target of a camera
================
*/
void CameraAttachToVehicle(sCamera *pCamera, sVehicle *pVehicle)
{
    pCamera->target.type = CAMERA_TARGET_VEHICLE;
    pCamera->target.pData = pVehicle;
    pCamera->target.pPos = &pVehicle->vehPhysics.Body.vPosition;
    pCamera->target.pMat = &pVehicle->vehPhysics.Body.mOrientation;
    pCamera->pCameraParams = pVehicle->pCameraParams;
}

/*
================
CameraDetach

Leaves a camera without a target
================
*/
void CameraDetach(sCamera *pCamera)
{
    pCamera->target.type = -1;
    pCamera->target.pData = NULL;
    pCamera->target.pPos = NULL;
    pCamera->target.pMat = NULL;
}

/*
================
CameraIsAttached

Whether a camera has a target
================
*/
bool CameraIsAttached(sCamera *pCamera)
{
    return pCamera->target.type != -1;
}

s32 gTTYcamData = 0;

/*
================
CameraProcess

Moves the players' cameras, each by the function of its mode, and works out how fast they move
================
*/
void CameraProcess(tTime time)
{
    static tTime tOld = 0;
    sCameraClass *pCameraVar = &gCameraVar;    // our name
    s32 i;

    CameraProcessHeli(time);

    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
        sCamera *pCamera = &pCameraVar->camera[i];
        sVec3 oldPos;

        oldPos = pCamera->pos;

        CameraProcessLerps(pCamera, time);
        CameraCommonFunctionality(pCamera);

        if (pCamera->pFnCameraMode) {
            pCameraVar->pCamera = pCamera;
            pCamera->pFnCameraMode(pCamera, time);
        }

        if (gTTYcamData) {
            DebugPrintf(0x100000, "pos( %f , %f , %f ) qtn( %f , %f , %f , %f) mode( %i )\n", pCamera->pos.x, pCamera->pos.y, pCamera->pos.z,
                    pCamera->qtn.w, pCamera->qtn.x, pCamera->qtn.y, pCamera->qtn.z, pCamera->mode);
        }

        Vec3_Sub(&pCamera->vel, &pCamera->pos, &oldPos);
        if (tOld < time) {
            Vec3_Scale(&pCamera->vel, 1000000.0f / (time - tOld));
        }
    }

    tOld = time;
}

/*
================
CameraFrameProcess

What the cameras do once a picture: in a race they follow the pads, in a replay they choose their modes
================
*/
void CameraFrameProcess(void)
{
    s32 i;
    sCameraClass *pCameraVar = &gCameraVar;

    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
        sCamera *pCamera = &pCameraVar->camera[i];    // our name

        if (pCamera->camGameMode == GAME_MODE_RACE) {
            CameraInput(pCamera, i);
        } else if (pCamera->camGameMode == GAME_MODE_REPLAY) {
            CameraReplayCamSelect(pCamera);
        }
    }
}

/*
================
CameraGenLookAt

The matrix with which something at pPos looks at pTargPos
================
*/
void CameraGenLookAt(sMat33 *pMat, sVec3 *pPos, sVec3 *pTargPos)
{
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;

    Vec3_Sub(&basisZ, pTargPos, pPos);
    Vec3_Normalise(&basisZ);

    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);

    Vec3_Cross(&basisY, &basisX, &basisZ);

    Mat33_SetWithBasisVectors(pMat, &basisX, &basisY, &basisZ);
}

/*
================
CameraLookAt

Turns a camera to a point
================
*/
void CameraLookAt(sCamera *pCamera, sVec3 *pPos)
{
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;

    Vec3_Sub(&basisZ, pPos, &pCamera->pos);
    Vec3_Normalise(&basisZ);

    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);

    Vec3_Cross(&basisY, &basisX, &basisZ);

    Mat33_SetWithBasisVectors(&pCamera->mat, &basisX, &basisY, &basisZ);
}

/*
================
CameraLookAtShake2

Turns a camera to its target as somebody would who holds it in the hand: late, with jerks and past the mark
================
*/
void CameraLookAtShake2(sCamera *pCamera, tTime time)
{
    sVec3 camBikeVec;
    sVec3 camBikeCamSpace;
    sVec3 pos;
    sVec3 centering;
    f32 angleChange;
    f32 mul;
    f32 scale;
    f32 xAngle;
    f32 yAngle;
    f32 speed;
    sShakeyCam *pSC;

    speed = ((sVehicle *) pCamera->target.pData)->vehPhysics.Body.vVelocityBody.z * 3600.0f / 1000.0f;
    pSC = &gShakeyCam[pCamera->shakeyCamNum];

    centering.x = (RandomGetNDRange2(0, 65535) % 500 - RandomGetNDRange2(0, 65535) % 500) * pSC->purturbationFactor;
    centering.y = (RandomGetNDRange2(0, 65535) % 500 - RandomGetNDRange2(0, 65535) % 500) * pSC->purturbationFactor;
    centering.z = (RandomGetNDRange2(0, 65535) % 500 - RandomGetNDRange2(0, 65535) % 500) * pSC->purturbationFactor;

    // BUG: the second line writes over the first one, so the target isn't disturbed at all
    Vec3_Add(&pos, pCamera->target.pPos, &centering);
    pos = *pCamera->target.pPos;

    // look ahead of it, the farther the faster it is
    scale = pSC->speedFactor * speed;
    pos.x += pCamera->target.pMat->Zx * scale;
    pos.y += pCamera->target.pMat->Zy * scale;
    pos.z += pCamera->target.pMat->Zz * scale;

    Vec3_Sub(&camBikeVec, &pos, &pCamera->pos);
    Vec3_MulMatTransp(&camBikeCamSpace, &camBikeVec, &pCamera->mat);

    yAngle = RAD2DEG(atan2f(camBikeCamSpace.x, camBikeCamSpace.z));
    if (yAngle > 180.0f) {
        yAngle -= 360.0f;
    }

    // it turns harder as long as it still moves away from the target: the two decays are 2
    if (pCamera->shakePointVel.y < 0.0f) {
        if (yAngle < 0.0f) {
            mul = 1.0f;
        } else {
            mul = pSC->yAxisDecay;
        }
    } else {
        if (yAngle < 0.0f) {
            mul = pSC->yAxisDecay;
        } else {
            mul = 1.0f;
        }
    }

    if (yAngle < 0.0f) {
        angleChange = -pSC->vel * mul;
    } else if (yAngle > 0.0f) {
        angleChange = pSC->vel * mul;
    } else {
        angleChange = 0.0f;
    }

    pCamera->shakePointVel.y += angleChange;
    pCamera->handShakeAngles.y += pCamera->shakePointVel.y;

    {
        f32 dist = sqrtf(camBikeCamSpace.x * camBikeCamSpace.x + camBikeCamSpace.z * camBikeCamSpace.z);    // our name

        xAngle = RAD2DEG(-atan2f(camBikeCamSpace.y, fabsf(dist)));
        if (xAngle > 180.0f) {
            xAngle -= 360.0f;
        }
    }

    if (pCamera->shakePointVel.x < 0.0f) {
        if (xAngle < 0.0f) {
            mul = 1.0f;
        } else {
            mul = pSC->xAxisDecay;
        }
    } else {
        if (xAngle < 0.0f) {
            mul = pSC->xAxisDecay;
        } else {
            mul = 1.0f;
        }
    }

    if (xAngle < 0.0f) {
        angleChange = -pSC->vel * mul;
    } else if (xAngle > 0.0f) {
        angleChange = pSC->vel * mul;
    } else {
        angleChange = 0.0f;
    }

    pCamera->shakePointVel.x += angleChange;

    pSC->twitchWait--;

    // now and then a jerk
    if (RandomGetNDRange2(0, 65535) % pSC->twitchfreq == 1) {
        pSC->twitchWait = pSC->twitchfreq;
        scale = pSC->twitchFactor;

        pCamera->shakePointVel.x += (RandomGetNDRange2(0, 65535) % 5 - RandomGetNDRange2(0, 65535) % 5) * scale;
        pCamera->shakePointVel.y += (RandomGetNDRange2(0, 65535) % 5 - RandomGetNDRange2(0, 65535) % 5) * scale;
    }

    pCamera->handShakeAngles.x += pCamera->shakePointVel.x;

    Mat33_SetRotXYZ(&pCamera->mat, pCamera->handShakeAngles.x * (65536.0f / 360.0f), pCamera->handShakeAngles.y * (65536.0f / 360.0f),
            pCamera->handShakeAngles.z * (65536.0f / 360.0f));
}

/*
================
CameraModeTrackInit

Puts a camera at the place of its camera beside the track, starts that one's animation if it has one, and turns it to its fixed direction or to a
point 1 to 2 m ahead of the target
================
*/
void CameraModeTrackInit(sCamera *pCamera, tTime time)
{
    sVec3 vLook;

    if (!pCamera->pActTrackCam) {
        return;
    }

    Vec3_Copy(&pCamera->pos, &pCamera->pActTrackCam->pos);

    if (pCamera->pActTrackCam->flags & TRACK_CAM_ANIMATED) {
        CameraAttachAnim(pCamera, pCamera->pActTrackCam->pCamAnim, 30.0f, time, NULL, -1, NULL, NULL);
        CameraModeAnim(pCamera, time);
    }

    if (pCamera->pActTrackCam->flags & TRACK_CAM_FIXED) {
        Qtn_ToMat(&pCamera->mat, &pCamera->pActTrackCam->qtn);
        return;
    }

    pCamera->vOffset.x = 0.0f;
    pCamera->vOffset.y = 0.0f;
    pCamera->vOffset.z = RandomGetNDRange2(100, 200) / 100.0f;

    Vec3_MulMat(&vLook, &pCamera->vOffset, pCamera->target.pMat);
    Vec3_AddEq(&vLook, pCamera->target.pPos);

    CameraLookAt(pCamera, &vLook);
    Qtn_FromMat(&pCamera->qtn, &pCamera->mat);
}

sVec3 gvVelDecayXYZ = { 0.98f, 0.98f, 0.98f };
f32 gBikeFallSlerp = 0.875f;

/*
================
CameraModeBikeFall

Lets a camera fly on slower and slower after the rider's fall, turned to the target
================
*/
void CameraModeBikeFall(sCamera *pCamera, tTime time)
{
    sVec3 delta_Vel;
    sMat33 mLookExact;
    sQtn qLookExact;
    sQtn qSlerp;

    // as if every picture took 10 ms
    Vec3_ScaleCopy(&delta_Vel, &pCamera->vel_Sim, 0.01f);
    Vec3_AddEq(&pCamera->pos, &delta_Vel);
    Vec3_Mul(&pCamera->vel_Sim, &pCamera->vel_Sim, &gvVelDecayXYZ);

    CameraGenLookAt(&mLookExact, &pCamera->pos, pCamera->target.pPos);
    Qtn_FromMat(&qLookExact, &mLookExact);
    Qtn_Slerp(&qSlerp, &qLookExact, &pCamera->qtn, gBikeFallSlerp);
    Qtn_ToMat(&pCamera->mat, &qSlerp);

    pCamera->qtn = qSlerp;
}

/*
================
CameraModeTrack

A camera beside the track: plays its animation if it has one and, unless its direction is fixed, turns to the target with a zoom that keeps its size
================
*/
void CameraModeTrack(sCamera *pCamera, tTime time)
{
    sVec3 vLook;
    sMat33 mLookExact;
    sQtn qLookExact;
    sQtn qSlerp;
    f32 dist;    // our name

    if (!pCamera->pActTrackCam) {
        return;
    }

    if (pCamera->pActTrackCam->flags & TRACK_CAM_ANIMATED) {
        CameraModeAnim(pCamera, time);
    }

    if (pCamera->pActTrackCam->flags & TRACK_CAM_FIXED) {
        return;
    }

    dist = CameraTargetDistance(pCamera);
    pCamera->fov = RAD2DEG(atanf(1.0f / dist)) * gCameraTrackFillFactor;
    if (pCamera->fov < gCameraTrackFovMin) {
        pCamera->fov = gCameraTrackFovMin;
    } else if (pCamera->fov > gCameraTrackFovMax) {
        pCamera->fov = gCameraTrackFovMax;
    }

    Vec3_MulMat(&vLook, &pCamera->vOffset, pCamera->target.pMat);
    Vec3_AddEq(&vLook, pCamera->target.pPos);

    // turn a part of the way only
    CameraGenLookAt(&mLookExact, &pCamera->pos, &vLook);
    Qtn_FromMat(&qLookExact, &mLookExact);
    Qtn_Slerp(&qSlerp, &qLookExact, &pCamera->qtn, gfTrackSlerp);
    Qtn_ToMat(&pCamera->mat, &qSlerp);

    pCamera->qtn = qSlerp;
}

/*
================
CameraModeHeliInit

Puts a camera into the helicopter, turned to a place near its target
================
*/
void CameraModeHeliInit(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sVec3 vLook;

    Vec3_Copy(&pCamera->pos, &pCameraVar->helicopter.vPos);

    vLook.x = RandomGetNDRange2(0, 1000) / 100.0f - 5.0f;
    vLook.y = RandomGetNDRange2(0, 1000) / 100.0f - 5.0f;
    vLook.z = RandomGetNDRange2(0, 1000) / 100.0f - 5.0f;
    Vec3_AddEq(&vLook, pCamera->target.pPos);

    CameraLookAt(pCamera, &vLook);
    Qtn_FromMat(&pCamera->qtn, &pCamera->mat);
}

/*
================
CameraModeHeli

Looks from the helicopter to the target, with a zoom that keeps its size
================
*/
void CameraModeHeli(sCamera *pCamera, tTime time)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sHelicopter *pHeli = &pCameraVar->helicopter;
    sMat33 mLookExact;
    sQtn qLookExact;
    sQtn qSlerp;

    if (pHeli->doFovZoom) {
        Vec3_Sub(&pHeli->vTargRel, pHeli->pTargPos, &pHeli->vPos);

        pHeli->fov = RAD2DEG(atanf(1.0 / sqrt(pHeli->fdsTarget))) * pHeli->fovFillFact;

        if (pHeli->fov < pHeli->minFov) {
            pHeli->fov = pHeli->minFov;
        } else if (pHeli->fov > pHeli->maxFov) {
            pHeli->fov = pHeli->maxFov;
        }

        pCamera->fov = pHeli->fov;
    } else {
        pCamera->fov = 60.0f;
    }

    pCamera->pos = pHeli->vPos;

    // turn a part of the way only
    CameraGenLookAt(&mLookExact, &pCamera->pos, pCamera->target.pPos);
    Qtn_FromMat(&qLookExact, &mLookExact);
    Qtn_Slerp(&qSlerp, &qLookExact, &pCamera->qtn, gfTrackSlerp);

    Qtn_ToMat(&pCamera->mat, &qSlerp);
    pCamera->qtn = qSlerp;
}

tTime colModDelay = 1000000;
f32 gCamColSphereR = 0.4f;

/*
================
CameraChaseCollisions

Brings a camera behind a vehicle up and nearer when something is between it and the vehicle or where it is going, and back when the way is free again
================
*/
void CameraChaseCollisions(sCamera *pCamera, tTime t, sVec3 *pChaseIdeal, sVec3 *pLookAtTarget)
{
    s32 numCols;
    sVec3 vPush;    // unused in the original as well: the debug info lists it
    sVec3 vTmp;     // unused in the original as well: the debug info lists it
    sDakColSphere aColSphere[7];
    sDakColSphereReport sphereRep;
    sVehicle *pVehicle;
    sLerp lerp;
    sVec3 vLookAtNorm;
    sMat33 mI;
    sVec3 vI;
    sVec3 vUp;
    sVec3 vTrans;    // unused in the original as well: the debug info lists it
    f32 fSphereRad;

    Vec3_Set(&vUp, 0.0f, 1.0f, 0.0f);
    pVehicle = pCamera->target.pData;

    Vec3_Sub(&vLookAtNorm, pLookAtTarget, pChaseIdeal);
    Vec3_Norm(&vLookAtNorm);

    Mat33_SetIdentity(&mI);
    Vec3_Set(&vI, 0.0f, 0.0f, 0.0f);

    // larger while it is up, so that it doesn't go to and fro
    if (pCamera->chaseCollisionPos == 0) {
        fSphereRad = gCamColSphereR;
    } else {
        fSphereRad = gCamColSphereR * 1.5f;
    }

    aColSphere[0].r = fSphereRad;
    aColSphere[1].r = fSphereRad;
    aColSphere[2].r = fSphereRad;
    aColSphere[3].r = fSphereRad;
    aColSphere[4].r = fSphereRad;
    aColSphere[5].r = fSphereRad;
    aColSphere[6].r = fSphereRad;

    // the place itself, two in the direction in which it moves, one behind it and three on the way to the vehicle
    aColSphere[0].pos = *pChaseIdeal;

    Vec3_ScaleCopy(&aColSphere[1].pos, &pCamera->vel, fSphereRad * 0.5f);
    Vec3_ScaleCopy(&aColSphere[2].pos, &pCamera->vel, fSphereRad * 0.25f);
    Vec3_ScaleCopy(&aColSphere[3].pos, &vLookAtNorm, fSphereRad * -2.0f);
    Vec3_ScaleCopy(&aColSphere[4].pos, &vLookAtNorm, fSphereRad * 2.0f);
    Vec3_ScaleCopy(&aColSphere[5].pos, &vLookAtNorm, fSphereRad * 4.0f);
    Vec3_ScaleCopy(&aColSphere[6].pos, &vLookAtNorm, fSphereRad * 6.0f);

    Vec3_AddEq(&aColSphere[1].pos, pChaseIdeal);
    Vec3_AddEq(&aColSphere[2].pos, pChaseIdeal);
    Vec3_AddEq(&aColSphere[3].pos, pChaseIdeal);
    Vec3_AddEq(&aColSphere[4].pos, pChaseIdeal);
    Vec3_AddEq(&aColSphere[5].pos, pChaseIdeal);
    Vec3_AddEq(&aColSphere[6].pos, pChaseIdeal);

    numCols = DakCollideSphereList(&pVehicle->vehPhysics, aColSphere, 7, &vI, &mI, &sphereRep, 1);

    if (VehicleCameraCollision(aColSphere, 7)) {
        printf("CAMERA - VEHICLE COLLISION\n");
        numCols++;
    }

    if (numCols > 0) {
        lerp.startTime = t;
        lerp.endTime = t + 500000;
        lerp.pVar = &pCamera->fChaseOffsetXRot;
        lerp.end = 31.5f * RADIANS_PER_DEGREE;
        lerp.start = pCamera->fChaseOffsetXRot;
        lerp.bDead = false;
        CameraAddLerp(pCamera, &lerp);

        lerp.startTime = t;
        lerp.endTime = t + 500000;
        lerp.pVar = &pCamera->fChaseOffsetScale;
        lerp.end = 0.8f;
        lerp.start = pCamera->fChaseOffsetScale;
        lerp.bDead = false;
        CameraAddLerp(pCamera, &lerp);

        pCamera->tLastCollMod = t;
        pCamera->chaseCollisionPos = 1;
    } else {
        lerp.startTime = t;
        lerp.endTime = t + 500000;
        lerp.pVar = &pCamera->fChaseOffsetXRot;
        lerp.end = 0.0f;
        lerp.start = pCamera->fChaseOffsetXRot;
        lerp.bDead = false;
        CameraAddLerp(pCamera, &lerp);

        lerp.startTime = t;
        lerp.endTime = t + 500000;
        lerp.pVar = &pCamera->fChaseOffsetScale;
        lerp.end = 1.0f;
        lerp.start = pCamera->fChaseOffsetScale;
        lerp.bDead = false;
        CameraAddLerp(pCamera, &lerp);

        pCamera->tLastCollMod = t;
        pCamera->chaseCollisionPos = 0;
    }
}

/*
================
CameraModeChase

Follows a vehicle from behind, somewhat late in place and direction, and goes round to its front when it drives backwards
================
*/
void CameraModeChase(sCamera *pCamera, tTime time)
{
    sVec3 newCamPos;
    sVec3 targetNewCamPos;
    sVec3 diff;
    sVec3 LookAt;
    sVec3 chaseOffset;
    sVec3 lookAtOffset;
    sVec3 vecLerp;
    sMat33 tmpMat;

    chaseOffset = pCamera->chaseOffset;
    lookAtOffset = pCamera->chaseLookAt;
    tmpMat = pCamera->sChase.mVehThetaPhi;

    CameraCheckReversal(pCamera, time);

    vecLerp.x = vecLerp.z = pCamera->posLerpFactor;
    vecLerp.y = gCheck1;

    // 0 in normal driving, half a turn when it goes backwards
    Vec3_RotY(&chaseOffset, (s32) (pCamera->chaseYRotatation * (65536.0f / (2.0f * PI))) & 0xffff);
    Vec3_RotY(&lookAtOffset, (s32) (pCamera->chaseYRotatation * (65536.0f / (2.0f * PI))) & 0xffff);

    LookAt = lookAtOffset;
    Vec3_MulMat(&LookAt, &LookAt, &pCamera->sChase.mVehTheta);
    Vec3_AddEq(&LookAt, pCamera->target.pPos);

    Vec3_MulMat(&targetNewCamPos, &chaseOffset, &tmpMat);
    Vec3_Add(&newCamPos, pCamera->target.pPos, &targetNewCamPos);

    CameraChaseCollisions(pCamera, time, &newCamPos, &LookAt);

    // up and nearer, if something is in the way
    if (!pCamera->bLookBack) {
        Vec3_RotX(&chaseOffset, (s32) (pCamera->fChaseOffsetXRot * (65536.0f / (2.0f * PI))) & 0xffff);
    } else {
        Vec3_RotX(&chaseOffset, -(s32) (pCamera->fChaseOffsetXRot * (65536.0f / (2.0f * PI))) & 0xffff);
    }

    Vec3_MulMat(&targetNewCamPos, &chaseOffset, &tmpMat);
    Vec3_Add(&newCamPos, pCamera->target.pPos, &targetNewCamPos);

    Vec3_Sub(&diff, &newCamPos, &LookAt);
    Vec3_Scale(&diff, pCamera->fChaseOffsetScale);
    pCamera->fChaseDistance = Vec3_Len(&diff);
    Vec3_Add(&newCamPos, &diff, &LookAt);

    if (!pCamera->bLookBack) {
        // go a part of the way only, but keep the distance
        Vec3_Sub(&diff, &newCamPos, &pCamera->pos);
        Vec3_Mul(&diff, &diff, &vecLerp);
        Vec3_Add(&newCamPos, &pCamera->pos, &diff);

        {
            sVec3 toLookAt;
            f32 scale;

            Vec3_Sub(&toLookAt, &newCamPos, &LookAt);
            scale = pCamera->fChaseDistance / Vec3_Len(&toLookAt);
            Vec3_Scale(&toLookAt, scale);
            Vec3_Add(&newCamPos, &LookAt, &toLookAt);
        }
    }

    pCamera->pos = newCamPos;

    {
        sQtn qtnTarget;
        sQtn qtnTemp;

        CameraLookAt(pCamera, &LookAt);
        Qtn_FromMat(&qtnTarget, &pCamera->mat);
        Qtn_Slerp(&qtnTemp, &pCamera->qtn, &qtnTarget, pCamera->angleSlerpFactor);
        pCamera->qtn = qtnTemp;
        Qtn_ToMat(&pCamera->mat, &pCamera->qtn);
    }

    CameraUpdateProjMat(pCamera);
}

/*
================
CameraAnimGetFramePos

Does nothing
================
*/
void CameraAnimGetFramePos(sVec3 *pPos, f32 time, f32 fps, u32 flags)
{
}

/*
================
CameraAnimGetFrameMat

Does nothing
================
*/
void CameraAnimGetFrameMat(sMat33 *pMat, f32 time, f32 fps, u32 flags)
{
}

f32 grx = 2.0f * PI;
f32 gry = 0.0f;
f32 grz = 0.0f;

/*
================
CameraModeAnim

Moves a camera along its animation, in the world or together with a vehicle, and calls what is to be called at a frame and at the end
================
*/
void CameraModeAnim(sCamera *pCamera, tTime time)
{
    sVec3 *pFramePos;
    sVec3 *pNextFramePos;
    sCameraAnimCtrl *pAnimCtrl;
    f32 f;
    f32 beta;
    f32 alpha;    // our name
    s32 i;
    sQtn qF;
    sQtn chaseQtn;      // unused in the original as well: the debug info lists it
    sVec3 chasePos;     // unused in the original as well: the debug info lists it
    sMat33 chaseMat;    // unused in the original as well: the debug info lists it
    static s32 lastFrameCall = -1;
    tTime ms = time / 1000;    // our name

    pAnimCtrl = &pCamera->animCamCtrl;

    if (!pAnimCtrl->pAnimCam) {
        return;
    }

    f = ms - pAnimCtrl->tStart;
    f /= pAnimCtrl->frameLen;

    pAnimCtrl->fIdx = f;
    pAnimCtrl->tween = f - pAnimCtrl->fIdx;

    alpha = pAnimCtrl->tween;
    beta = 1.0f - alpha;

    pAnimCtrl->nfIdx = pAnimCtrl->fIdx + 1;

    if (pAnimCtrl->nfIdx > pAnimCtrl->pAnimCam->numFrames && pAnimCtrl->pFnCamExit) {
        pAnimCtrl->pFnCamExit(pCamera, time);
    }

    for (i = 0; i < pAnimCtrl->numTrig; i++) {
        if (pAnimCtrl->fIdx == pAnimCtrl->aTrigger[i].frameNum && lastFrameCall != pAnimCtrl->fIdx) {
            pAnimCtrl->aTrigger[i].pFn(pCamera, time);
            lastFrameCall = pAnimCtrl->aTrigger[i].frameNum;
        }
    }

    // 1: from the end back to the beginning. All others stay at the last frame
    if (pAnimCtrl->pAnimCam->flags & 1) {
        pAnimCtrl->fIdx %= pAnimCtrl->pAnimCam->numFrames;
        pAnimCtrl->nfIdx %= pAnimCtrl->pAnimCam->numFrames;
    } else {
        if (pAnimCtrl->fIdx < 0) {
            pAnimCtrl->fIdx = 0;
            pAnimCtrl->nfIdx = 0;
        } else if (pAnimCtrl->fIdx >= pAnimCtrl->pAnimCam->numFrames - 1) {
            pAnimCtrl->fIdx = pAnimCtrl->pAnimCam->numFrames - 1;
            pAnimCtrl->nfIdx = pAnimCtrl->pAnimCam->numFrames - 1;
        }
    }

    {
        sQtn q1;
        sQtn q2;

        pFramePos = &pAnimCtrl->pAnimCam->pFramePos[pAnimCtrl->fIdx];
        pNextFramePos = &pAnimCtrl->pAnimCam->pFramePos[pAnimCtrl->nfIdx];

        SceneCameraGetQtn(&q1, pAnimCtrl->fIdx, pAnimCtrl->pAnimCam);
        SceneCameraGetQtn(&q2, pAnimCtrl->nfIdx, pAnimCtrl->pAnimCam);

        Qtn_Slerp(&qF, &q1, &q2, pAnimCtrl->tween);
    }

    pCamera->pos.x = beta * pFramePos->x + alpha * pNextFramePos->x;
    pCamera->pos.y = beta * pFramePos->y + alpha * pNextFramePos->y;
    pCamera->pos.z = beta * pFramePos->z + alpha * pNextFramePos->z;

    if (pAnimCtrl->pVeh) {
        // the animation is the way to the place behind the vehicle, so add this place as CameraModeChase finds it
        sChaseParams *pCp = pAnimCtrl->pChaseParams;
        sMat33 tmpMat;
        sVec3 newCamPos;
        sVec3 LookAt;
        sVec3 vecLerp;
        sVec3 chaseOffset;
        sVec3 lookAtOffset;
        sVec3 targetNewCamPos;
        sVec3 diff;
        sMat33 mFinal;    // unused in the original as well: the debug info lists it
        sMat33 mCam;      // unused in the original as well: the debug info lists it

        Vec3_MulMat(&pCamera->pos, &pCamera->pos, &pAnimCtrl->pVeh->vehPhysics.Body.mOrientation);

        tmpMat = pCamera->sChase.mVehThetaPhi;

        vecLerp.x = vecLerp.z = pCamera->posLerpFactor;
        vecLerp.y = gCheck1;

        chaseOffset = pCp->vehicleChaseOffset;
        lookAtOffset = pCp->vehicleLookatOffset;

        Vec3_RotY(&chaseOffset, (s32) (pCamera->chaseYRotatation * (65536.0f / (2.0f * PI))) & 0xffff);
        Vec3_RotY(&lookAtOffset, (s32) (pCamera->chaseYRotatation * (65536.0f / (2.0f * PI))) & 0xffff);

        LookAt = lookAtOffset;
        Vec3_MulMat(&LookAt, &LookAt, &pCamera->sChase.mVehTheta);
        Vec3_AddEq(&LookAt, pCamera->target.pPos);

        Vec3_MulMat(&targetNewCamPos, &chaseOffset, &tmpMat);
        Vec3_Add(&newCamPos, pCamera->target.pPos, &targetNewCamPos);

        CameraChaseCollisions(pCamera, time, &newCamPos, &LookAt);

        Vec3_RotX(&chaseOffset, (s32) (pCamera->fChaseOffsetXRot * (65536.0f / (2.0f * PI))) & 0xffff);

        Vec3_MulMat(&targetNewCamPos, &chaseOffset, &tmpMat);
        Vec3_Add(&newCamPos, pCamera->target.pPos, &targetNewCamPos);

        Vec3_Sub(&diff, &newCamPos, &LookAt);
        Vec3_Scale(&diff, pCamera->fChaseOffsetScale);
        pCamera->fChaseDistance = Vec3_Len(&diff);
        Vec3_Add(&newCamPos, &diff, &LookAt);

        {
            sVec3 toLookAt;
            f32 scale;

            Vec3_Sub(&toLookAt, &newCamPos, &LookAt);
            scale = pCamera->fChaseDistance / Vec3_Len(&toLookAt);
            Vec3_Scale(&toLookAt, scale);
            Vec3_Add(&newCamPos, &LookAt, &toLookAt);
        }

        Vec3_AddEq(&pCamera->pos, &newCamPos);

        CameraLookAt(pCamera, &LookAt);
        Qtn_FromMat(&pCamera->qtn, &pCamera->mat);
    } else {
        Qtn_ToMat(&pCamera->mat, &qF);
    }

    // in the last frames, change to the zoom of the camera that comes after it
    if (pAnimCtrl->exitLerpStart > 0 && pAnimCtrl->fIdx > pAnimCtrl->exitLerpStart) {
        sQtn qT;    // unused in the original as well: the debug info lists it
        f32 a;
        f32 b;

        a = (f32) (pAnimCtrl->fIdx - pAnimCtrl->exitLerpStart) / (pAnimCtrl->pAnimCam->numFrames - pAnimCtrl->exitLerpStart);
        if (a > 1.0f) {
            a = 1.0f;
        }
        b = 1.0f - a;

        pCamera->fov = pAnimCtrl->pChaseParams->fov * a + b * 60.0f;
        CameraUpdateProjMat(pCamera);
    }
}

/*
================
CameraModeBonnet

Keeps the camera at a place in or on the vehicle
================
*/
void CameraModeBonnet(sCamera *pCamera, tTime time)
{
    sVec3 bonnetPos;
    sMat33 fixedRot;

    Vec3_MulMat(&bonnetPos, &pCamera->fixedParams.bonCamPos, pCamera->target.pMat);

    Mat33_SetRotXYZFloat(&fixedRot, pCamera->fixedParams.bonCamAngs.x, pCamera->fixedParams.bonCamAngs.y, pCamera->fixedParams.bonCamAngs.z);
    Mat33_Mul(&pCamera->mat, &fixedRot, pCamera->target.pMat);
    Vec3_Add(&pCamera->pos, pCamera->target.pPos, &bonnetPos);

    CameraUpdateProjMat(pCamera);
}

/*
================
CameraModeDebugTop

Looks at the vehicle from high above
================
*/
void CameraModeDebugTop(sCamera *pCamera, tTime time)
{
    sVec3 vertVect;
    sVehicle *pVehicle;

    pVehicle = pCamera->target.pData;

    vertVect.x = 0.0f;
    vertVect.y = 400.0f;
    vertVect.z = 10.0f;
    Vec3_Add(&pCamera->pos, &vertVect, &pVehicle->vehPhysics.Body.vPosition);
    CameraLookAt(pCamera, &pVehicle->vehPhysics.Body.vPosition);
    CameraUpdateProjMat(pCamera);
}

/*
================
CameraModeFree

Flies about with the first pad: the right stick turns, the direction buttons and L1 and L2 move, square is slow and R1 fast. L1 and R1 together put
the first vehicle where the camera is, with L2 upside down, and go back to the view from behind
================
*/
void CameraModeFree(sCamera *pCamera, tTime time)
{
    s32 cp = 0;
    f32 strafe = gStrafeDelta;
    f32 move = gMoveDelta;
    f32 scale = gCameraMidScale;
    s8 xAxis;
    s8 yAxis;
    static tTime oldTime;
    f32 tSlice;

    tSlice = time - oldTime;
    oldTime = time;

    xAxis = InputPadGetStick2X(cp);
    yAxis = InputPadGetStick2Y(cp);

    // put the vehicle here
    if (InputPadIsButtonHeld(cp, PAD_L1) && InputPadIsButtonHeld(cp, PAD_R1)) {
        sMat33 mat;

        if (InputPadIsButtonHeld(cp, PAD_L2)) {
            sMat33 tmpMat;
            sQtn tmpQtn;

            Mat33_SetRotZFloat(&tmpMat, PI);
            Qtn_FromMat(&tmpQtn, &tmpMat);
            gVehicleVar.Vehicle[0].vehPhysics.Body.qOrientation = tmpQtn;
        }

        Mat33_SetIdentity(&mat);
        gVehicleVar.Vehicle[0].vehPhysics.Body.vPosition = pCamera->pos;
        PointMassResets(&gVehicleVar.Vehicle[0].vehPhysics, pCamera->pos.x, pCamera->pos.y, pCamera->pos.z, &mat);

        CameraSetMode(pCamera, CAMERA_MODE_CHASE_HIGH, pCamera->target.pData, NULL);
        return;
    }

    if (InputPadIsButtonHeld(cp, PAD_SQUARE)) {
        scale = gCameraLowScale;
    } else if (InputPadIsButtonHeld(cp, PAD_R1)) {
        scale = gCameraHighScale;
    }

    // all four speeds grow over gAccelFrames pictures
    if (abs(xAxis) > 40) {
        if (gSpinFrames < gAccelFrames) {
            gSpinFrames++;
        }

        pCamera->angles.y += xAxis * tSlice * 1e-08f * sqrtf(scale) * gSpinFrames / gAccelFrames;
    } else {
        gSpinFrames = 0;
    }

    if (abs(yAxis) > 40) {
        if (gTiltFrames < gAccelFrames) {
            gTiltFrames++;
        }

        pCamera->angles.x += yAxis * tSlice * 1e-08f * sqrtf(scale) * gTiltFrames / gAccelFrames;
    } else {
        gTiltFrames = 0;
    }

    Mat33_SetRotXYZFloat(&pCamera->mat, pCamera->angles.x, pCamera->angles.y, pCamera->angles.z);

    {
        sVec3 srcVec;
        sVec3 dstVec;

        memset(&srcVec, 0, sizeof(sVec3));

        if (InputPadIsButtonHeld(cp, PAD_DPAD_UP)) {
            if (gMoveFrames < gAccelFrames) {
                gMoveFrames++;
            }

            srcVec.z += move * gMoveFrames / gAccelFrames;
        } else if (InputPadIsButtonHeld(cp, PAD_DPAD_DOWN)) {
            if (gMoveFrames < gAccelFrames) {
                gMoveFrames++;
            }

            srcVec.z -= move * gMoveFrames / gAccelFrames;
        } else {
            gMoveFrames = 0;
        }

        if (InputPadIsButtonHeld(cp, PAD_DPAD_LEFT)) {
            if (gStrafeFrames < gAccelFrames) {
                gStrafeFrames++;
            }

            srcVec.x -= strafe * gStrafeFrames / gAccelFrames;
        } else if (InputPadIsButtonHeld(cp, PAD_DPAD_RIGHT)) {
            if (gStrafeFrames < gAccelFrames) {
                gStrafeFrames++;
            }

            srcVec.x += strafe * gStrafeFrames / gAccelFrames;
        } else {
            gStrafeFrames = 0;
        }

        if (InputPadIsButtonHeld(cp, PAD_L1)) {
            srcVec.y += move;
        } else if (InputPadIsButtonHeld(cp, PAD_L2)) {
            srcVec.y -= move;
        }

        Vec3_Scale(&srcVec, scale);
        Vec3_MulMat(&dstVec, &srcVec, &pCamera->mat);

        // forwards and up at the same time: keep the height if it would hardly change
        if (InputPadIsButtonHeld(cp, PAD_DPAD_UP) && InputPadIsButtonHeld(cp, PAD_L1)) {
            if (fabsf(dstVec.y) < gMoveDelta * 0.4f) {
                dstVec.y = 0.0f;
            }
        }

        Vec3_AddEq(&pCamera->pos, &dstVec);
    }

    CameraUpdateProjMat(pCamera);
}

/*
================
CameraModeFreeLookAt

Turns the camera to its target
================
*/
void CameraModeFreeLookAt(sCamera *pCamera, tTime time)
{
    CameraLookAt(pCamera, pCamera->target.pPos);
}

/*
================
CameraProcessLerps

Goes on with what a camera changes smoothly
================
*/
void CameraProcessLerps(sCamera *pCamera, tTime time)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!pCamera->lerp[i].bDead) {
            CameraProcessLerp(&pCamera->lerp[i], time);
        }
    }
}

/*
================
CameraProcessLerp

Sets a number between its start and its end by the time, and drops the entry when the end is reached
================
*/
void CameraProcessLerp(sLerp *pLerp, tTime time)
{
    f32 t;

    t = (f32) (time - pLerp->startTime) / (f32) (pLerp->endTime - pLerp->startTime);
    t = MIN(t, 1.0f);

    if (t >= 0.0f) {
        *pLerp->pVar = t * (pLerp->end - pLerp->start) + pLerp->start;
    }

    if (t >= 1.0f) {
        pLerp->bDead = true;
    }
}

/*
================
CameraAddLerp

Lets a camera change a number smoothly. The entry takes the first free place, or the place of one for the same number. Returns its place, or NULL when
all four are in use
================
*/
sLerp *CameraAddLerp(sCamera *pCamera, sLerp *pLerp)
{
    s32 i;    // our name

    if (pCamera->numLerps >= 4) {
        return NULL;
    }

    for (i = 0; i < 4; i++) {
        if (pCamera->lerp[i].bDead == true || pCamera->lerp[i].pVar == pLerp->pVar) {
            pCamera->lerp[i] = *pLerp;
            return &pCamera->lerp[i];
        }
    }

    return NULL;
}

/*
================
CameraInitLerp

Frees the four places for such changes
================
*/
void CameraInitLerp(sCamera *pCamera)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        pCamera->lerp[i].bDead = true;
        pCamera->lerp[i].pVar = NULL;
    }
}

f32 gfAccConst = 0.00005f;
f32 gfSpeedInterpol = 40.0f;
f32 gfQSlerp = 0.0f;
s32 gHeliTTY = 0;

/*
================
CameraProcessHeli

Flies the helicopter along its route, so fast that it stays near its target, and turns it to the target
================
*/
void CameraProcessHeli(tTime time)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sHelicopter *pHeli = &pCameraVar->helicopter;
    sVec3 vOff;    // unused in the original as well: the debug info lists it
    f32 fTimeSlice;
    f32 splComp;
    sQtn qLean;    // unused in the original as well: the debug info lists it
    sQtn qLaCar;
    sQtn qLaSpline;    // unused in the original as well: the debug info lists it
    sQtn qHeli;        // unused in the original as well: the debug info lists it
    sMat33 mLean;      // unused in the original as well: the debug info lists it
    sMat33 mLaCar;
    sMat33 mLaSpline;    // unused in the original as well: the debug info lists it
    sVec3 vLeanAxis;     // unused in the original as well: the debug info lists it

    if (!pHeli->bHeli) {
        return;
    }

    fTimeSlice = (time - pHeli->tLast) * 1e-06f;

    pHeli->splT = SplineAdvancePos(pHeli->pSpl, &pHeli->vPos, pHeli->splT, pHeli->fSpeed * fTimeSlice);

    SplineGetPosVel(pHeli->pSpl, NULL, &pHeli->vSplineDir, pHeli->splT);
    Vec3_Norm(&pHeli->vSplineDir);
    Vec3_ScaleCopy(&pHeli->vVel, &pHeli->vSplineDir, pHeli->fSpeed);

    Vec3_Sub(&pHeli->vTargRel, pHeli->pTargPos, &pHeli->vPos);
    pHeli->fdsTarget = Vec3_LenSquared(&pHeli->vTargRel);

    // how far the target is ahead on the route
    pHeli->fTargRelDot = Vec3_Dot(&pHeli->vTargRel, &pHeli->vSplineDir);

    splComp = pHeli->fTargRelDot * gfAccConst;
    splComp *= pHeli->fdsTarget;

    pHeli->fAcc = splComp * splComp * splComp - pHeli->fDamp * pHeli->fSpeed;

    if (pHeli->fAcc > pHeli->fMaxAcc) {
        pHeli->fAcc = pHeli->fMaxAcc;
    } else if (pHeli->fAcc < -pHeli->fMaxAcc) {
        pHeli->fAcc = -pHeli->fMaxAcc;
    }

    pHeli->fSpeed += pHeli->fAcc * fTimeSlice;

    if (pHeli->fSpeed > pHeli->fMaxSpeed) {
        pHeli->fSpeed = pHeli->fMaxSpeed;
    } else if (pHeli->fSpeed < -pHeli->fMaxSpeed) {
        pHeli->fSpeed = -pHeli->fMaxSpeed;
    }

    pHeli->tLast = time;

    // turn to the target, but stay level
    {
        sVec3 vLevTarg;

        vLevTarg.x = pHeli->pTargPos->x;
        vLevTarg.z = pHeli->pTargPos->z;
        vLevTarg.y = pHeli->vPos.y;

        CameraGenLookAt(&mLaCar, &pHeli->vPos, &vLevTarg);
        Qtn_FromMat(&qLaCar, &mLaCar);
    }

    pHeli->fMainRotAng += pHeli->fMainRotAngVel * fTimeSlice;
    pHeli->fRearRotAng += pHeli->fRearRotAngVel * fTimeSlice;

    if (pHeli->soundSourceNum != -1) {
        Snd_3DProps props;

        SndOverrideVol(pHeli->soundSourceNum, 100);
        props.position = pHeli->vPos;
        props.velocity = pHeli->vVel;
        SndSet3Dprops(pHeli->soundSourceNum, &props);
    }

    pHeli->boundBox.pos = pHeli->vPos;
    pHeli->boundBox.axes = pHeli->mMat;

    // the replay may only choose it when it is within 100 m
    pHeli->bHeliSelect = true;
    if (pHeli->fdsTarget > 10000.0f) {
        pHeli->bHeliSelect = false;
        pHeli->flags |= 1;
    } else {
        pHeli->flags &= ~1;
    }

    Qtn_ToMat(&pHeli->mMat, &qLaCar);
}

s32 gCamTrackTTY = 0;

/*
================
CameraReplayTrigger

The camera beside the track that is in charge of the place where the target is, or NULL
================
*/
sCameraTrigger *CameraReplayTrigger(sCamera *pCamera)
{
    sCameraClass *pCameraVar = &gCameraVar;    // our name
    sCameraTrackCamList *pTcl;
    sVec3 *pVehPos;
    s32 i;
    sCameraTrigger *pC;

    pVehPos = pCamera->target.pPos;
    pTcl = pCameraVar->pTrackCam;

    pCamera->pActTrackCam = NULL;
    if (pTcl) {
        for (i = 0; i < pTcl->numCams; i++) {
            pC = &pTcl->pTrackCam[i];
            if (CameraTrackCamTest(pC, pVehPos)) {
                pCamera->pActTrackCam = &pCameraVar->pTrackCam->pTrackCam[i];
                return pCamera->pActTrackCam;
            }
        }
    }

    gCamTrackTTY = false;

    return NULL;
}

/*
================
BoxTestAABB

Whether a point is in a box
================
*/
bool BoxTestAABB(sVec3 *pPos, sVec3 *pMin, sVec3 *pMax)
{
    if (pPos->x < pMin->x) {
        return false;
    }
    if (pPos->x > pMax->x) {
        return false;
    }
    if (pPos->z < pMin->z) {
        return false;
    }
    if (pPos->z > pMax->z) {
        return false;
    }
    if (pPos->y < pMin->y) {
        return false;
    }
    if (pPos->y > pMax->y) {
        return false;
    }

    return true;
}

f32 gScale = 0.05f;
sVec2 gHeli2dOff = { 100.0f, 100.0f };

/*
================
LineRenderCross

Draws a cross on the map of the helicopter's route
================
*/
void LineRenderCross(sVec3 *pPos, f32 size, f32 fZVal, u8 r, u8 g, u8 b)
{
    sVec3 ho0, ho1, ho2, ho3, ho4;

    ho0.x = (pPos->x - gSplineStart.x) * gScale + gHeli2dOff.x;
    ho0.y = (pPos->z - gSplineStart.y) * gScale + gHeli2dOff.y;
    ho0.z = fZVal;

    ho1.x = ho0.x + size;
    ho1.y = ho0.y + size;
    ho1.z = fZVal;

    ho2.x = ho0.x + size;
    ho2.y = ho0.y - size;
    ho2.z = fZVal;

    ho3.x = ho0.x - size;
    ho3.y = ho0.y + size;
    ho3.z = fZVal;

    ho4.x = ho0.x - size;
    ho4.y = ho0.y - size;
    ho4.z = fZVal;

    DbgRenderAddLine(&ho0, &ho1, r, g, b);
    DbgRenderAddLine(&ho0, &ho2, r, g, b);
    DbgRenderAddLine(&ho0, &ho3, r, g, b);
    DbgRenderAddLine(&ho0, &ho4, r, g, b);
}

/*
================
CameraHeliRenderSpline2d

Draws a map of the helicopter's route, with a green cross for the helicopter and a blue one for its target
================
*/
void CameraHeliRenderSpline2d(void)
{
    sSpline *pSpl;
    sSplineKnot *pKnot;
    sVec3 *pHeliPos = &gCameraVar.helicopter.vPos;
    s32 knot;
    sVec3 p1, p2;
    f32 fZVal;

    fZVal = DbgEnter2DMode();    // BUG: it returns a float, but this file takes it for an int and gets what stands in another register

    pSpl = gCameraVar.helicopter.pSpl;

    gSplineStart.x = pSpl->pKnot[0].pos.x;
    gSplineStart.y = pSpl->pKnot[0].pos.z;

    DbgRenderResetLineList();

    for (knot = 0; knot < pSpl->numKnots - 1; knot++) {
        pKnot = &pSpl->pKnot[knot];
        p1.x = (pKnot->pos.x - gSplineStart.x) * gScale + gHeli2dOff.x;
        p1.y = (pKnot->pos.z - gSplineStart.y) * gScale + gHeli2dOff.y;
        p1.z = fZVal;

        pKnot++;

        p2.x = (pKnot->pos.x - gSplineStart.x) * gScale + gHeli2dOff.x;
        p2.y = (pKnot->pos.z - gSplineStart.y) * gScale + gHeli2dOff.y;
        p2.z = fZVal;

        DbgRenderAddLine(&p1, &p2, 255, 255, 255);
    }

    LineRenderCross(pHeliPos, 5.0f, fZVal, 0, 255, 0);
    LineRenderCross(gCameraVar.helicopter.pTargPos, 5.0f, fZVal, 0, 0, 255);

    DbgRenderDrawLineList();
    DbgExit2DMode();
    XMatrixMode(X_MODEL);
    XEnable(X_DEPTH_TEST);
}

/*
================
CameraHeliRenderSpline

Draws the helicopter's route in the world
================
*/
void CameraHeliRenderSpline(void)
{
    sSpline *pSpl = gCameraVar.helicopter.pSpl;
    s32 knot;

    XPushMatrix();
    XLoadIdentity();

    DbgRenderSetLineZTest(true);
    for (knot = 0; knot < pSpl->numKnots - 1; knot++) {
        DbgRenderAddLine(&pSpl->pKnot[knot].pos, &pSpl->pKnot[knot + 1].pos, 255, 255, 255);
    }

    XPopMatrix();
}

/*
================
CameraHeliRender

Draws the helicopter with its rotors
================
*/
void CameraHeliRender(void)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sHelicopter *pHeli = &pCameraVar->helicopter;
    sSkeletonNode *pSNM;
    sSkeletonNode *pSNR;
    eCullResult cullRes;

    if (pHeli->bHeli) {
        pSNM = SkeletonFindNodeByTag(pHeli->pHeliSkel, 1);
        pSNR = SkeletonFindNodeByTag(pHeli->pHeliSkel, 2);

        cullRes = CameraCullOBBParts(pCameraVar->pCamera, &pHeli->boundBox.pos, &pHeli->boundBox.axes, &pHeli->boundBox.h);
        if (cullRes != CAMERA_CULL_OUTSIDE) {
            if (cullRes == CAMERA_CULL_INSIDE) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }

            // move the places of the lights with it
            {
                sCarEffectPositions *pEffList;
                s32 i;

                pEffList = pHeli->pEffectPos;

                for (i = 0; i < pEffList->numPos; i++) {
                    Vec3_MulMat(&pEffList->pPos[i].pos, &gCameraVar.pCamLvlRes->pHeliRes->pHeliEffList->pPos[i].pos, &pHeli->mMat);
                    Vec3_AddEq(&pEffList->pPos[i].pos, &pHeli->vPos);
                }
            }

            Mat33_SetRotXYZFloat(&pSNM->localMat, 0.0f, pHeli->fMainRotAng, 0.0f);
            Mat33_SetRotXYZFloat(&pSNR->localMat, pHeli->fRearRotAng, 0.0f, 0.0f);

            XEnable(X_DEPTH_TEST);
            XDepthMask(true);
            XEnable(X_LIGHTING);
            XEnable(X_ALPHA_TEST);
            XAlphaFunc(X_COMP_GREATER, 224);
            XAlphaFailFunc(X_FAIL_FRAME);
            XMatrixMode(X_MODEL);
            XPushMatrix();
            XLoadIdentity();
            SkeletonUpdate(pHeli->pHeliSkel, &pHeli->vPos, &pHeli->mMat);
            SkeletonRender(pHeli->pHeliSkel, 0, 0, cullRes);
            XPopMatrix();
            XDisable(X_LIGHTING);
            XAlphaFailFunc(X_FAIL_NOTHING);
            XAlphaFunc(X_COMP_ALWAYS, 0);
            XDisable(X_ALPHA_TEST);
        }
    }
}

/*
================
CameraSetHeliTarget

Does nothing
================
*/
void CameraSetHeliTarget(sVec3 *pVehiclePos, tTime time)
{
}

/*
================
CameraModeChaseInit

Puts a camera behind its target at once
================
*/
void CameraModeChaseInit(sCamera *pCamera)
{
    sVec3 newCamPos;
    sVec3 targetNewCamPos;
    sVec3 diff;
    sVec3 LookAt;
    sVec3 chaseOffset;
    sVec3 lookAtOffset;

    chaseOffset = pCamera->chaseOffset;
    lookAtOffset = pCamera->chaseLookAt;

    Vec3_MulMat(&targetNewCamPos, &chaseOffset, pCamera->target.pMat);
    Vec3_Add(&newCamPos, pCamera->target.pPos, &targetNewCamPos);

    Vec3_MulMat(&LookAt, &lookAtOffset, pCamera->target.pMat);
    Vec3_Add(&LookAt, pCamera->target.pPos, &LookAt);

    Vec3_Sub(&diff, &newCamPos, &pCamera->pos);
    Vec3_Add(&newCamPos, &pCamera->pos, &diff);
    pCamera->pos = newCamPos;

    pCamera->fChaseOffsetXRot = 0.0f;
    pCamera->fChaseOffsetScale = 1.0f;

    pCamera->chaseYRotatation = 0.0f;
    CameraInitLerp(pCamera);

    {
        sQtn qtnTarget;
        sQtn qtnTemp;

        CameraLookAt(pCamera, &LookAt);
        Qtn_FromMat(&qtnTarget, &pCamera->mat);

        qtnTemp = qtnTarget;
        pCamera->qtn = qtnTemp;
        Qtn_ToMat(&pCamera->mat, &pCamera->qtn);
    }

    pCamera->sChase.chaseFrame = 0;
    pCamera->sChase.fPhiSmoothSum = 0.0f;
    pCamera->sChase.fPhiSmooth = 0.0f;
}

/*
================
CameraTargetDistance

How far a camera is from its target
================
*/
f32 CameraTargetDistance(sCamera *pCamera)
{
    sVec3 toTarget;

    Vec3_Sub(&toTarget, &pCamera->pos, pCamera->target.pPos);

    return Vec3_Len(&toTarget);
}

f32 gCamWideRatio = 16.0f / 9.0f;

/*
================
CameraUpdateProjMat

Sets the projection from a camera's field of view and the shape of the television
================
*/
void CameraUpdateProjMat(sCamera *pCamera)
{
    if (!gMainVar.wideScreen) {
        gCameraVar.aspect = 4.0f / 3.0f;
    } else {
        gCameraVar.aspect = gCamWideRatio;
    }

    XProjection(pCamera->fov, gCameraVar.aspect, gNearPlane, gFarPlane);
}

/*
================
CameraAddTrackCam

Adds a camera beside the track, up to 256 of them. Only its place is kept: the box in which it is used isn't
================
*/
void CameraAddTrackCam(sVec3 *pPos, sVec3 *pAABBMin, sVec3 *pAABBMax)
{
    sCameraTrackCamList *pTcl = gCameraVar.pTrackCam;
    sCameraTrigger *pTrackCam;

    if (pTcl->numCams < 256) {
        pTrackCam = &pTcl->pTrackCam[pTcl->numCams++];
        pTrackCam->pos = *pPos;
    }
}

static f32 gfDbgScale = 0.1f;

/*
================
CameraDbgRenderTrackCamBox

Draws a line across the box of a camera beside the track, on a small map
================
*/
void CameraDbgRenderTrackCamBox(sCameraTrigger *pTc, f32 zval, u8 r, u8 g, u8 b)
{
    sVec3 b1, b2;
    sVec3 b3;    // unused in the original as well: the debug info lists it
    sVec3 b4;    // unused in the original as well: the debug info lists it
    f32 xo, zo;

    xo = gCameraVar.pCamera->pos.x;
    zo = gCameraVar.pCamera->pos.z;

    b1.x = (pTc->planes[0].p1.d - xo) * gfDbgScale;
    b1.y = (pTc->planes[2].p1.d - zo) * gfDbgScale;
    b1.z = zval;

    b2.x = (pTc->planes[0].d2 - xo) * gfDbgScale;
    b2.y = (pTc->planes[2].d2 - zo) * gfDbgScale;
    b2.z = zval;

    DbgRenderAddLine(&b1, &b2, r, g, b);
}

/*
================
CameraRender

Does nothing
================
*/
void CameraRender(void)
{
}

/*
================
CameraCheckArial

Lets the camera stay behind and look when all wheels of the vehicle are off the ground for a while. It is to go back to the mode from before when the
vehicle lands. Nothing calls this
================
*/
void CameraCheckArial(sCamera *pCamera, tTime time)
{
    sVehicle *pVeh;
    sVehiclePhysics *pPhys;
    u32 uptime = 150;
    s32 wIdx;
    u32 noArial = 0;
    static f32 hack_copy_of_vert_offset;    // unused in the original as well: the debug info lists it
    static eCameraMode lastCamMode;

    pVeh = pCamera->target.pData;
    pPhys = &pVeh->vehPhysics;

    for (wIdx = 0; wIdx < pPhys->noOfWheels; wIdx++) {
        if (pPhys->wheel[wIdx].uOffGroundCount > uptime) {
            noArial++;
        }
    }

    // BUG: nothing sets arialFollow to 1, so the camera never goes back
    if (pCamera->arialFollow == 1 && noArial == 0) {
        CameraSetMode(pCamera, lastCamMode, pCamera->target.pData, NULL);
        DebugPrintf(0x100000, "AH BACK TO EARTH\n");
    } else if (noArial == pPhys->noOfWheels && pCamera->arialFollow == 0) {
        lastCamMode = pCamera->mode;
        CameraSetMode(pCamera, CAMERA_MODE_FREE_LOOKAT, pCamera->target.pData, NULL);
        DebugPrintf(0x100000, "GOING BALLISTIC\n");
    }
}

/*
================
CameraInput

Lets a player change the view of a camera and look back. A player with a steering wheel can do that on a pad, too, which is two ports further
================
*/
void CameraInput(sCamera *pCamera, s32 player)
{
    static u64 lastCameraChange = 0;
    u32 cp = player;
    u32 cp2 = -1;
    eCameraInput cin = CAMERA_INPUT_NONE;
    eInputPadButton key;
    bool bLookBack = true;

    if (gGamePad.playerData[cp].data.asBits.flagWheelSteer) {
        cp2 = cp + 2;
    }

    if (IGFeckOff || gFeckLibVar.currentMenu < 2 || gFeckLibVar.currentMenu == 12) {
        if (gGamePad.playerData[cp].data.asBits.flagWheelSteer) {
            if (InputPadGetCaps(cp2) & 0x80) {
                if (InputPadIsButtonHit(cp2, PAD_TRIANGLE) && !gMenuExtraRender) {
                    cin = CAMERA_INPUT_NEXT;
                }
            } else {
                bLookBack = false;
                if (InputPadIsButtonHit(cp2, PAD_L1) && !gMenuExtraRender) {
                    cin = CAMERA_INPUT_NEXT;
                }
            }
        }
        if (InputPadIsButtonHit(cp, PAD_TRIANGLE) && !gMenuExtraRender) {
            cin = CAMERA_INPUT_NEXT;
        }
    }

    if (IGFeckOff || gFeckLibVar.currentMenu < 2) {
        if (gGamePad.padSetup[cp] == GAME_PAD_SETUP_C) {
            key = PAD_CROSS;
        } else {
            key = PAD_L1;
        }
        if (InputPadIsButtonHit(cp, key)) {
            pCamera->bLookBack = true;
            CameraSetMode(pCamera, pCamera->mode, pCamera->target.pData, NULL);
        } else if (InputPadIsButtonReleased(cp, key)) {
            pCamera->bLookBack = false;
            CameraSetMode(pCamera, pCamera->mode, pCamera->target.pData, NULL);
        }

        if (cp2 != -1 && bLookBack) {
            if (InputPadIsButtonHit(cp2, PAD_L2)) {
                pCamera->bLookBack = true;
                CameraSetMode(pCamera, pCamera->mode, pCamera->target.pData, NULL);
            } else if (InputPadIsButtonReleased(cp2, PAD_L2)) {
                pCamera->bLookBack = false;
                CameraSetMode(pCamera, pCamera->mode, pCamera->target.pData, NULL);
            }
        }
    }

    if (pCamera->camGameMode == GAME_MODE_RACE && pCamera->mode != CAMERA_MODE_ANIM) {
        if (cin == CAMERA_INPUT_NEXT) {
            CameraNextMode(pCamera);
        } else if (cin == CAMERA_INPUT_PREV) {
            CameraPrevMode(pCamera);
        }
    } else if (pCamera->camGameMode == GAME_MODE_REPLAY) {
        if (pCamera->replayCon == CAMERA_REPLAY_CYCLE) {
            if (cin == CAMERA_INPUT_NEXT) {
                CameraNextReplayMode(pCamera);
            } else if (cin == CAMERA_INPUT_PREV) {
                CameraPrevReplayMode(pCamera);
            }
        } else if (pCamera->replayCon == CAMERA_REPLAY_RANDOM) {
            CameraReplayCamSelect(pCamera);
        }
    }
}

/*
================
CameraResetViewPort

Draws to the whole screen again
================
*/
void CameraResetViewPort(void)
{
    sCameraViewPort *pVp;

    pVp = &gCameraViewPorts[CAMERA_VIEWPORT_1_PLAYER];
    XDrawOffset(pVp->offx, pVp->offy);
    XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
}

/*
================
CameraCheckReversal

Turns the camera behind the vehicle to the front within half a second when the vehicle goes backwards fast, and back when it goes forwards again
================
*/
void CameraCheckReversal(sCamera *pCam, tTime time)
{
    sVehicle *pVeh;
    sLerp lerp;

    pVeh = pCam->target.pData;

    if (pVeh->vehPhysics.Body.fSpeed > 7.5f && pVeh->vehPhysics.gear == -1 && !pCam->chaseReversing
            && !pCam->chaseCollisionPos) {
        pCam->reverseFlag = 1;
        pCam->chaseReversing = 1;
    } else if (pVeh->vehPhysics.Body.fSpeed > 7.5f && pVeh->vehPhysics.gear > 0 && pCam->chaseReversing) {
        pCam->reverseFlag = 1;
        pCam->chaseReversing = 0;
    }

    if (pCam->reverseFlag && (!pCam->pRevLerp || pCam->pRevLerp->bDead)) {
        pCam->reverseFlag = 0;

        if (pCam->chaseReversing) {
            lerp.start = 0.0f;
            lerp.end = PI;
        } else {
            lerp.start = PI;
            lerp.end = 2.0f * PI;
        }

        lerp.bDead = false;
        lerp.startTime = time;
        lerp.endTime = time + 500000;
        lerp.pVar = &pCam->chaseYRotatation;

        CameraAddLerp(pCam, &lerp);
    }
}

/*
================
CameraConvertRHtoLH

Transposes a matrix and turns the Z axis round
================
*/
void CameraConvertRHtoLH(sMat44 *pMat)
{
    sMat44 lh;

    lh.Xx = pMat->Xx;
    lh.Yx = pMat->Xy;
    lh.Zx = -pMat->Xz;
    lh.Wx = pMat->Xw;

    lh.Xy = pMat->Yx;
    lh.Yy = pMat->Yy;
    lh.Zy = -pMat->Yz;
    lh.Wy = pMat->Yw;

    lh.Xz = -pMat->Zx;
    lh.Yz = -pMat->Zy;
    lh.Zz = pMat->Zz;
    lh.Wz = -pMat->Zw;

    lh.Xw = pMat->Wx;
    lh.Yw = pMat->Wy;
    lh.Zw = -pMat->Wz;
    lh.Ww = pMat->Ww;

    *pMat = lh;
}

/*
================
CameraGenerateProjMtx

The matrix of a projection. fovy is the angle from the bottom to the top in degrees, aspect the width divided by the height
================
*/
void CameraGenerateProjMtx(sMat44 *pProj, f32 fovy, f32 aspect, f32 nearz, f32 farz)
{
    f32 top, bottom;
    f32 left, right;

    top = nearz * tanf(fovy * 0.5f * RADIANS_PER_DEGREE);
    bottom = -top;
    left = bottom * aspect;
    right = top * aspect;

    memset(pProj, 0, sizeof(sMat44));

    pProj->Xx = (2.0f * nearz) / (right - left);
    pProj->Zx = (right + left) / (right - left);

    pProj->Yy = (2.0f * nearz) / (top - bottom);
    pProj->Zy = (top + bottom) / (top - bottom);

    pProj->Zz = (farz + nearz) / (farz - nearz);
    pProj->Wz = (2.0f * farz * nearz) / (farz - nearz);

    pProj->Zw = 1.0f;
}

/*
================
CameraSetView

Sets the matrices of the world and of the projection from a camera
================
*/
void CameraSetView(sCamera *pCam)
{
    sVec3 vDoll;

    XMatrixMode(X_VIEW);

    XLoadIdentity();
    pCam->invMat = pCam->mat;
    Mat33_Transpose(&pCam->invMat);

    XMultMatrix33(&pCam->invMat);

    // BUG: the test is the wrong way round, so fDoll never moves the camera
    if (pCam->fDoll != 0.0f) {
        XTranslate(-pCam->pos.x, -pCam->pos.y, -pCam->pos.z);
    } else {
        Vec3_Copy(&vDoll, (sVec3 *) &pCam->mat.Zx);
        Vec3_Scale(&vDoll, pCam->fDoll);
        Vec3_AddEq(&vDoll, &pCam->pos);

        XTranslate(-vDoll.x, -vDoll.y, -vDoll.z);
    }

    pCam->dx = 320.0f / tanf(pCam->fov * 0.5f * RADIANS_PER_DEGREE);
    pCam->dy = pCam->dx * (1.3333f * 0.8f);

    CameraUpdateProjMat(pCam);

    CameraGenerateProjMtx(&pCam->matProj, pCam->fov, gCameraVar.aspect, gNearPlane, gFarPlane);
}

/*
================
CameraSetAspectRatio

Sets the width of the picture divided by its height
================
*/
void CameraSetAspectRatio(f32 aspect)
{
    sCameraClass *pCameraVar = &gCameraVar;

    pCameraVar->aspect = aspect;
}

/*
================
CameraReplayModeAllowed

Whether a replay can change to a mode: not to the one it has, to the helicopter only when that is near enough, and to the cameras beside the track
only where one of them is in charge
================
*/
bool CameraReplayModeAllowed(eCameraMode newMode, sCamera *pCamera)
{
    sCameraClass *pCamVar = &gCameraVar;

    if (newMode == pCamera->mode) {
        return false;
    }

    switch (newMode) {
    case CAMERA_MODE_HELI:
        if (pCamVar->helicopter.bHeliSelect) {
            return true;
        }
        return false;
    case CAMERA_MODE_TRACK:
        if (pCamera->pActTrackCam != NULL) {
            return true;
        }
        return false;
    default:
        break;
    }

    return true;
}

/*
================
CameraHeliLvlInit

Prepares the helicopter for a level: 50 m along its route, with its figure, its sound and room for the places of its lights
================
*/
void CameraHeliLvlInit(sSpline *pSpl, sCamHeliRes *pHeliRes)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sHelicopter *pHeli = &pCameraVar->helicopter;
    sSkeletonDef *pHeliSkelDef = (sSkeletonDef *) pHeliRes->pHeliSkelDef;

    memset(pHeli, 0, sizeof(*pHeli));

    pHeli->pSpl = NULL;
    pHeli->bHeli = false;
    pHeli->bHeliSelect = false;
    pHeli->soundSourceNum = -1;

    if (pSpl) {
        sSpline *pHeliSpl;    // our name

        pHeli->pTargPos = &gVehicleVar.pVehicle->vehPhysics.Body.vPosition;
        pHeli->pTargVel = &gVehicleVar.pVehicle->vehPhysics.Body.vVelocity;

        pHeli->pSpl = pSpl;
        pHeli->knot = -1;
        pHeli->knot = CameraHeliNearestKnot(pHeli->pTargPos);

        Mat33_SetIdentity(&pHeli->mMat);

        pHeli->fMaxAcc = 2.5f;
        pHeli->fMaxSpeed = 20.0f;
        pHeli->fDamp = 0.3f;

        pHeliSpl = pHeli->pSpl;
        pHeli->splT = 0.0f;

        pHeli->fov = 60.0f;
        pHeli->fovFillFact = 10.0f;
        pHeli->fSpeed = 5.0f;
        pHeli->fAcc = 0.0f;
        pHeli->doFovZoom = true;
        pHeli->minFov = 30.0f;
        pHeli->maxFov = 60.0f;

        pHeli->fLenHeliSpl = SplineGetLength(pHeliSpl);
        pHeli->fLenPerKnot = pHeli->fLenHeliSpl / pHeli->pSpl->numKnots;

        pHeli->fTDelta = 20.0f / pHeli->fLenHeliSpl;

        pHeli->pHeliSkel = SkeletonCreate(pHeliSkelDef);
        SkeletonSetDetail(pHeli->pHeliSkel, pHeliRes->pDetailList, 0, 0);

        Vec3_Sub(&pHeli->boundBox.h, &pHeli->pHeliSkel->bbMax, &pHeli->pHeliSkel->bbMin);
        Vec3_Scale(&pHeli->boundBox.h, 0.5f);

        pHeli->splT = 50.0f / pHeli->fLenHeliSpl;
        SplineGetPos(pHeli->pSpl, &pHeli->vPos, pHeli->splT);

        pHeli->fMainRotAngVel = -PI;
        pHeli->fRearRotAngVel = 2.0f * PI;
        pHeli->fMainRotAng = 0.0f;
        pHeli->fRearRotAng = 0.0f;

        pHeli->xAng = 0.0f;
        pHeli->yAng = 0.0f;

        if (pHeli->pSpl && pHeli->pHeliSkel) {
            pHeli->bHeli = true;
        }

        pHeli->soundSourceNum = SndCreateSource(gSoundVar.gameplayBank, 4);
        if (pHeli->soundSourceNum != -1) {
            Snd_3DProps props;

            SndOverrideVol(pHeli->soundSourceNum, 0);
            props.position = pHeli->vPos;
            props.velocity.x = 0.0f;
            props.velocity.y = 0.0f;
            props.velocity.z = 0.0f;
            SndSet3Dprops(pHeli->soundSourceNum, &props);
            SndPlay(pHeli->soundSourceNum, 0);
        }

        if (MemBlockAllocLo((memHandle *) &pHeli->pEffectPos, sizeof(sCarEffectPositions) + pHeliRes->pHeliEffList->numPos * sizeof(sCarEffectPos))) {
            pHeli->pEffectPos->numPos = pHeliRes->pHeliEffList->numPos;
            pHeli->pEffectPos->pPos = (sCarEffectPos *) (pHeli->pEffectPos + 1);
        } else {
            pHeli->pEffectPos = NULL;
        }
    }
}

/*
================
CameraHeliLvlTerm

Frees the helicopter with its sound at the end of a level
================
*/
void CameraHeliLvlTerm(void)
{
    sHelicopter *pHeli = &gCameraVar.helicopter;

    if (pHeli->soundSourceNum != -1) {
        SndStop(pHeli->soundSourceNum);
        SndDestroySource(pHeli->soundSourceNum, SND_DESTROY_NOW);
        pHeli->soundSourceNum = -1;
    }

    if (pHeli->pHeliSkel) {
        SkeletonDelete(&pHeli->pHeliSkel);
    }

    if (pHeli->pEffectPos) {
        MemBlockFree((memHandle *) &pHeli->pEffectPos);
    }
}

/*
================
CameraHeliNearestKnot

The knot of the helicopter's route that is nearest to a point, or -1
================
*/
s32 CameraHeliNearestKnot(sVec3 *pPos)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sSpline *pSpl;
    f32 fMinDist;
    s32 nearKnot;
    s32 k;
    f32 fDist;    // our name

    pSpl = pCameraVar->helicopter.pSpl;
    fMinDist = 1e9f;
    nearKnot = -1;

    for (k = 0; k < pSpl->numKnots; k++) {
        fDist = Vec3_SquareDistance(&pSpl->pKnot[k].pos, pPos);

        if (fDist < fMinDist) {
            nearKnot = k;
            fMinDist = fDist;
        }
    }

    return nearKnot;
}

/*
================
CameraExit321Mode

Gives a player the view that the options choose when the countdown is over
================
*/
void CameraExit321Mode(sCamera *pCamera, tTime t)
{
    s32 initChase = false;
    s32 mode = gFrontEndVar.gameData.defaultView[pCamera->num];

    pCamera->camIdx = CameraGetIdxFromMode(mode);
    CameraSetMode(pCamera, mode, pCamera->target.pData, &initChase);
}

/*
================
CameraFinishIntro

Ends the flight over the track before a race
================
*/
void CameraFinishIntro(sCamera *pCamera, tTime t)
{
    gGameVar.restart = true;
    SoundKillIntroFlyby();
}

/*
================
CameraFadeToBlack

Lets a camera's picture turn black within a second
================
*/
void CameraFadeToBlack(sCamera *pCamera, tTime t)
{
    CameraFade(pCamera, 1.0f, 0, 0, 0, 255);
}

/*
================
CameraFade

Lets the colour over a camera's picture change to another one in fDuration seconds
================
*/
void CameraFade(sCamera *pCamera, f32 fDuration, u8 r, u8 g, u8 b, u8 a)
{
    sCameraViewPort *pVp;

    pVp = pCamera->pViewPort;

    pVp->colourDat.cStart = pVp->colourDat.c;
    pVp->colourDat.cEnd = (a << 24) | (r << 16) | (b << 8) | b;    // BUG: takes b for green, too

    pVp->colourDat.tLen = (tTime) (fDuration * 1000000.0f);
    pVp->colourDat.tStart = gGameVar.gameTickTime;
}

/*
================
CameraVehicleFadeReturn

A task: goes back to the colour from before CameraVehicleResetFade. pData is the camera
================
*/
void CameraVehicleFadeReturn(void *pData, s32 val)
{
    sCamera *pCamera;    // our name
    u8 a;                // our name
    u8 r;                // our name
    u8 g;                // our name
    u8 b;                // our name

    pCamera = pData;

    a = (pCamera->colReturn & 0xFF000000) >> 24;
    r = (pCamera->colReturn & 0x00FF0000) >> 16;
    g = (pCamera->colReturn & 0x0000FF00) >> 8;
    b = pCamera->colReturn & 0x000000FF;

    CameraFade(pCamera, pCamera->fadeDuration, r, g, b, a);
    pCamera->fading = false;
}

/*
================
CameraVehicleResetFade

Fades to a colour and back, each in the same time, while a vehicle is put back on the track. Does nothing while that goes on
================
*/
void CameraVehicleResetFade(sCamera *pCamera, f32 duration, u8 r, u8 g, u8 b, u8 a)
{
    if (!pCamera->fading) {
        pCamera->colReturn = pCamera->pViewPort->colourDat.c;
        pCamera->fadeDuration = duration;
        pCamera->fading = true;

        CameraFade(pCamera, duration, r, g, b, a);
        TaskSet(&pCamera->fadeTask, CameraVehicleFadeReturn, pCamera, gGameVar.gameTickTime + duration * 1000000.0f);
        TaskCachedInsert(&pCamera->fadeTask);
    }
}

/*
================
CameraFadeLerp

Goes on with the change of the colours over the cameras' pictures
================
*/
void CameraFadeLerp(tTime t)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sCamera *pCam;
    sCameraViewPort *pVp;
    s32 cam;
    u8 r;
    u8 g;
    u8 b;    // our name
    u8 a;
    f32 alpha;
    f32 beta;

    for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
        pCam = &pCameraVar->camera[cam];
        pVp = pCam->pViewPort;

        if (pVp->colourDat.c != pVp->colourDat.cEnd) {
            alpha = (f32) (t - pVp->colourDat.tStart) / (f32) pVp->colourDat.tLen;
            beta = 1.0f - alpha;

            a = ((pVp->colourDat.cStart & 0xFF000000) >> 24) * beta + alpha * ((pVp->colourDat.cEnd & 0xFF000000) >> 24);
            r = ((pVp->colourDat.cStart & 0x00FF0000) >> 16) * beta + alpha * ((pVp->colourDat.cEnd & 0x00FF0000) >> 16);
            g = ((pVp->colourDat.cStart & 0x0000FF00) >> 8) * beta + alpha * ((pVp->colourDat.cEnd & 0x0000FF00) >> 8);
            b = (pVp->colourDat.cStart & 0x000000FF) * beta + alpha * (pVp->colourDat.cEnd & 0x000000FF);

            pVp->colourDat.c = (a << 24) | (r << 16) | (g << 8) | b;
        }

        if (pVp->colourDat.tStart + pVp->colourDat.tLen < t) {
            pVp->colourDat.c = pVp->colourDat.cEnd;
        }
    }
}

/*
================
CameraFadeSet

Lays a colour over a camera's picture at once
================
*/
void CameraFadeSet(sCamera *pCamera, u8 r, u8 g, u8 b, u8 a)
{
    // BUG: takes b for green, too
    pCamera->pViewPort->colourDat.c = pCamera->pViewPort->colourDat.cEnd = (a << 24) | (r << 16) | (b << 8) | b;
}

/*
================
CameraAnimAddTrigger

Calls a function when a camera's animation comes to a frame
================
*/
void CameraAnimAddTrigger(sCamera *pCamera, u32 frame, fnCameraMode *pFn)
{
    sCameraAnimCtrl *pCtrl = &pCamera->animCamCtrl;
    sAnimTrigger *pTrig;

    pTrig = &pCtrl->aTrigger[pCtrl->numTrig];

    pTrig->frameNum = frame;
    pTrig->pFn = pFn;

    pCtrl->numTrig++;
}

f32 gFarCullPlane = 1000.0f;

/*
================
CameraUpdateViewFrustrum

Takes the planes at the sides of a camera's two frustums from the world's, turned round, and sets the near and the far one
================
*/
void CameraUpdateViewFrustrum(sCamera *pCamera)
{
    sWorldPlanes *pPlanes = &gWorldVar.planes;
    s32 p;
    sVec3 *pNC;
    sVec3 *pNW;

    for (p = 0; p < 4; p++) {
        pCamera->viewFrust.plane[p].d = pPlanes->screenPlanes[p].d;

        pNC = &pCamera->viewFrust.plane[p].n;
        pNW = &pPlanes->screenPlanes[p].n;
        pNC->x = -pNW->x;
        pNC->y = -pNW->y;
        pNC->z = -pNW->z;

        pCamera->guardFrust.plane[p].d = pPlanes->clipPlanes[p].d;

        pNC = &pCamera->guardFrust.plane[p].n;
        pNW = &pPlanes->clipPlanes[p].n;
        pNC->x = -pNW->x;
        pNC->y = -pNW->y;
        pNC->z = -pNW->z;
    }

    pNC = &pCamera->viewFrust.plane[4].n;
    pNC->x = -pCamera->mat.Zx;
    pNC->y = -pCamera->mat.Zy;
    pNC->z = -pCamera->mat.Zz;
    pCamera->viewFrust.plane[4].d = 0.5f - Vec3_Dot(pNC, &pCamera->pos);

    pNC = &pCamera->viewFrust.plane[5].n;
    pNC->x = pCamera->mat.Zx;
    pNC->y = pCamera->mat.Zy;
    pNC->z = pCamera->mat.Zz;
    pCamera->viewFrust.plane[5].d = -gFarCullPlane - Vec3_Dot(pNC, &pCamera->pos);

    // the larger frustum has no near and no far plane: two of its sides stand there once more
    pCamera->guardFrust.plane[4].n = pCamera->guardFrust.plane[0].n;
    pCamera->guardFrust.plane[4].d = pCamera->guardFrust.plane[0].d;

    pCamera->guardFrust.plane[5].n = pCamera->guardFrust.plane[1].n;
    pCamera->guardFrust.plane[5].d = pCamera->guardFrust.plane[1].d;
}

s32 gCamFontTest = 1;

/*
================
CameraInfoRender

Writes the number, the mode, the camera beside the track and the offset of each camera
================
*/
void CameraInfoRender(void)
{
    sCameraClass *pCamVar = &gCameraVar;
    sCamera *pCam;
    s32 cam;
    f32 fxDesc, fxData;
    f32 fy, fyd;

    fyd = 17.0f;

    for (cam = 0; cam < pCamVar->numCamerasActive; cam++) {
        fy = 325.0f;
        pCam = &pCamVar->camera[cam];
        fxDesc = cam * 320.0f + 20.0f;
        fxData = fxDesc + 120.0f;

        FontSetGroupFont(gpConsoleFontGroup, gCamFontTest);
        FontPrintf(fxDesc, fy, true, "CAM IDX");
        FontPrintf(fxData, fy, true, "%i", cam);
        fy += fyd;

        FontPrintf(fxDesc, fy, true, "MODE");
        FontPrintf(fxData, fy, true, "%s", gpCameraNames[pCam->mode]);
        fy += fyd;

        if (pCam->pActTrackCam) {
            FontPrintf(fxDesc, fy, true, "TRACK CAM");
            FontPrintf(fxData, fy, true, "%i", pCam->pActTrackCam->tag);
            fy += fyd;
        } else {
            FontPrintf(fxDesc, fy, true, "TRACK CAM");
            FontPrintf(fxData, fy, true, "none");
            fy += fyd;
        }

        FontPrintf(fxDesc, fy, true, "vOffset");
        FontPrintf(fxData, fy, true, "%4.2f %4.2f %4.2f", pCam->vOffset.x, pCam->vOffset.y, pCam->vOffset.z);
    }
}

/*
================
CameraRenderFade

Draws the colours over the cameras' pictures
================
*/
void CameraRenderFade(void)
{
    s32 cam;
    sCameraViewPort *pVp;
    sCameraClass *pCameraVar = &gCameraVar;

    XSetTexture(0, NULL);
    XEnable(X_BLEND);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);

    for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
        sXSprite *pS = &gCameraVar.fadeSprite;

        CameraResetViewPort();
        gCameraVar.pCamera = &pCameraVar->camera[cam];
        pVp = gCameraVar.pCamera->pViewPort;

        if (pVp->colourDat.c & 0xFF000000) {
            Vec2_Set(&pS->texture[0], 0.0f, 0.0f);
            Vec2_Set(&pS->texture[1], 0.0f, 0.0f);

            pS->pos[0].x = pVp->x;
            pS->pos[0].y = pVp->y;

            pS->pos[1].x = pVp->x + pVp->dx;
            pS->pos[1].y = pVp->y;

            pS->pos[2].x = pVp->x + pVp->dx;
            pS->pos[2].y = pVp->y + pVp->dy;

            pS->pos[3].x = pVp->x;
            pS->pos[3].y = pVp->y + pVp->dy;

            pS->a = (pVp->colourDat.c & 0xFF000000) >> 24;
            pS->r = (pVp->colourDat.c & 0x00FF0000) >> 16;
            pS->g = (pVp->colourDat.c & 0x0000FF00) >> 8;
            pS->b = pVp->colourDat.c & 0x000000FF;

            // a little larger than the view port, so that no line at the edge stays free
            pS->pos[0].x -= 0.5f;
            pS->pos[3].x -= 0.5f;

            pS->pos[1].x += 1.0f;
            pS->pos[2].x += 1.0f;

            pS->pos[2].y += 1.0f;
            pS->pos[3].y += 1.0f;

            // sprites are placed on a screen 640 wide
            if (XGetInteger(X_INTEGER_WIDTH) == 512) {
                pS->pos[0].x *= 640.0f / 512.0f;
                pS->pos[1].x *= 640.0f / 512.0f;
                pS->pos[2].x *= 640.0f / 512.0f;
                pS->pos[3].x *= 640.0f / 512.0f;
            }

            XDepthMask(false);
            XSprite(pS);
            XDepthMask(true);
        }
    }
}

/*
================
CameraSetVersion

Sets which modes a player may choose
================
*/
void CameraSetVersion(eCameraVersion vers)
{
    sCameraClass *pCameraVar = &gCameraVar;

    pCameraVar->version = vers;
}

/*
================
CameraVehicleReset

Puts a player's camera behind the vehicle after the vehicle was put back on the track
================
*/
void CameraVehicleReset(sVehicle *pVehicle)
{
    sCameraClass *pCameraVar = &gCameraVar;
    sCamera *pCamera;

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        pCamera = &pCameraVar->camera[pVehicle->idx];
        pCamera->target.pMat = &pVehicle->vehPhysics.Body.mOrientation;
        pCamera->target.pPos = &pVehicle->vehPhysics.Body.vPosition;

        if (pCamera->mode >= CAMERA_MODE_CHASE_CLOSE && pCamera->mode <= CAMERA_MODE_CHASE_HIGH) {
            CameraModeChaseInit(pCamera);
        }

        CameraInitLerp(pCamera);
        pCamera->chaseYRotatation = 0.0f;
        pCamera->chaseReversing = false;
    }
}
