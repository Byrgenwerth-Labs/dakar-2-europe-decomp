// VehicleResetVehicle (ParisDakar2/CODE/MAIN/src/Vehicle.c, 0x0015E868, 2252 bytes): 20 of 563 instructions differ, only in the stack slots of seven spilled addresses
//
// OPEN: the original had four to seven instructions more than this version when the compiler looked for common expressions, and they are gone in the end. The seven addresses (&pVehicle->carEffect,
// &topMin, &pVP->vBoxV[1], &topMax, &botMin, &botMax, pVP->bodySphereList) get their registers, and later their stack slots, in the order of the compiler's hash table (gcse), and its size
// is half the number of the function's instructions, | 1. Here it is 243; the order of the original's slots, 160(sp) to 184(sp), comes out with 245 (488 to 491 instructions; or with 255). With any
// statement of five to seven instructions whose result nothing reads (tried in front of `yAngle = ...`) all 563 match. The records of the locals and blocks are the same as the original's.
// The original's line numbers leave room for it: nothing is recorded between 2998 and 3004, 3008 and 3018 and between 3045 and 3068.
// Tried: initialisers for pHit, half_knot and position, other loops, pSpline read again, nested conditions, temporaries for the angle and the position (about 100 forms).
// So a statement is missing that nothing reads. Nothing says which one it was, so it isn't written.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"
#include "maths/inc/maths.h"

f32 gResetData[4] = { -1239.0f, -188.0f, -2587.0f };

f32 gSnapY = 0.5f;

/*
================
VehicleResetVehicle

Puts a vehicle back on its way after a crash: on the spline of the computer-driven vehicles where it was last, or on a dune level near its next
checkpoint, on the ground, at rest and in neutral
================
*/
void VehicleResetVehicle(sVehicle *pVehicle)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehiclePhysics *pVP = &pVehicle->vehPhysics;

    if (pVehicle->vehType == VEHICLE_TYPE_BIKE && pVehicle->vehicleRider.physFallen && pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        sCamera *pCamera = &gCameraVar.camera[pVehicle->idx];    // our name

        CameraSetMode(pCamera, pVehicle->vehicleRider.camera_mode, pVehicle, NULL);
    }

    // BUG: the first vehicle's direction, not this one's
    Qtn_FromEuler(&pVehicle->vehPhysics.Body.qOrientation, 0.0f, pVehicleVar->pVehicle->vehPhysics.Body.fFacing, 0.0f);
    Vec3_Set(&pVehicle->vehPhysics.Body.vVelocity, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pVehicle->vehPhysics.Body.vAngularVelocity, 0.0f, 0.0f, 0.0f);

    if (gLevelVar.pLevelRes->pAIData && pVehicle->progress.pSpline) {
        sVec3 pos;
        sVec3 pos2;
        sVec3 diff;
        sMat33 mat;
        f32 yAngle;
        sSpline *pSpline = pVehicle->progress.pSpline;    // our name
        f32 half_knot = 0.5f / pSpline->numKnots;
        float position = pVehicle->progress.spline_pos;

        if (gLevelVar.pLevelRes->pDuneLevel) {
            sDakColTriProp *pHit;    // our name

            pos2 = *TriggerGetPos(pVehicle->pCheckPointTrigger);
            pos = pVehicle->vehPhysics.Body.vPosition;
            Vec3_Sub(&diff, &pos, &pos2);
            Vec3_Normalise(&diff);
            Vec3_ScaleAdd(&pos, &diff, -10.0f);

            do {
                pHit = DakColRayCastDown(&pos);
                pos.y += 0.25f;
            } while (!pHit->hasHit);

            pos.y += 6.0f;
            pHit = DakColRayCastDown(&pos);
            pos.y = pHit->lastHit.y;
        } else {
            SplineGetPos(pSpline, &pos, position);
            SplineGetPos(pSpline, &pos2, position + half_knot);
            Vec3_Sub(&diff, &pos, &pos2);
        }

        yAngle = atan2f(diff.x, diff.z) - PI;
        Mat33_SetRotXYZFloat(&mat, 0.0f, yAngle, 0.0f);

        pos.y += gSnapY;
        VehicleGroundSnap(&mat, &pos);

        pVP->Body.vPosition = pos;
        pVP->Body.vPosition.y += 0.8f;
        printf("VRESET: position reset to : %f, %f, %f\n", pos.x, pos.y, pos.z);

        Qtn_FromMat(&pVP->Body.qOrientation, &mat);
        PointMassResets(pVP, pVP->Body.vPosition.x, pVP->Body.vPosition.y, pVP->Body.vPosition.z, &mat);
        pVP->engine.gearNewGear = 0;
        pVP->gear = 0;
        pVP->gearratio = 0.0f;
        pVP->gearratioBeforeAdjustments = 0.0f;
        pVP->engine.gearChangeTick = 0;
        pVP->engine.fRPS = 0.0f;
        pVP->engine.fInputAccel = 0.0f;
        pVP->acceleration = 0.0f;
        pVP->bOffBike = false;

        {
            sVec3 topMin;
            sVec3 topMax;
            sVec3 botMin;
            sVec3 botMax;

            Vec3_Sub(&topMin, &pVP->vBoxV[0], &pVP->vBoxH[0]);
            Vec3_Add(&topMax, &pVP->vBoxV[0], &pVP->vBoxH[0]);
            Vec3_Sub(&botMin, &pVP->vBoxV[1], &pVP->vBoxH[1]);
            Vec3_Add(&botMax, &pVP->vBoxV[1], &pVP->vBoxH[1]);
            pVP->numBodySpheres = CarPhysicsInitBodySpheres(pVP, pVP->bodySphereList, 26, &topMin, &topMax, &botMin, &botMax);
        }
    }

    pVP->Body.vPosition.y += 2.0f;
    pVehicle->progress.reverse_position = pVehicle->progress.absolute_position - 0.5f;
    pVehicle->bWrongWay = false;
    ScriptSetLevelVar(SCRIPT_LEVELVAR_PLAYERGOINGWRONGWAY, 0);
    VehicleBikeSetStartState(pVehicle, 0.0f);
    CameraVehicleReset(pVehicle);
    CarFxReset(&pVehicle->carEffect);
}
