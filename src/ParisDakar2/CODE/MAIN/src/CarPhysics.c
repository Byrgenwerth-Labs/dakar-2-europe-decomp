// CarPhysics.c -- how the vehicles drive: engine and gears, tyres, suspension, damage, and the point masses that they are made of

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/qtn.h"
#include "snd/inc/snd.h"

sPartSysClass gPSys;

f32 gDAMtyreStart = 10.0f;
f32 gDAMtyreScale = 0.005f;
f32 gDAMsteerImpact = 0.1001f;
f32 gDAMengineStart = 12.0f;
f32 gDAMengineScale = 0.005f;

f32 gAckDegree = 0.1f;

f32 gNormalGravity = 9.80665f * 1.75f;
f32 gFlightGravity = 9.80665f * 2.15f;

// how much grip each material gives for each tyre pressure and each compound, and how much it damages
MATperformance MATp[12] = {
    { { 0.9f, 1.0f, 1.0f, 1.1f, 1.1f }, { 0.9f, 1.0f, 1.0f, 1.0f, 0.9f }, 0.4f },
    { { 0.9f, 1.0f, 1.0f, 1.1f, 1.0f }, { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, 0.5f },
    { { 1.2f, 1.1f, 1.0f, 0.9f, 0.8f }, { 1.4f, 1.2f, 1.0f, 0.8f, 0.6f }, 0.1f },
    { { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, 0.5f },
    { { 1.4f, 1.2f, 1.0f, 0.9f, 0.8f }, { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, 0.7f },
    { { 0.9f, 1.0f, 1.0f, 1.0f, 0.9f }, { 0.9f, 1.0f, 1.0f, 1.0f, 0.9f }, 0.2f },
    { { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, { 0.9f, 1.0f, 1.0f, 1.0f, 0.9f }, 0.5f },
    { { 1.0f, 1.1f, 1.0f, 1.0f, 0.9f }, { 0.8f, 0.9f, 1.0f, 0.9f, 0.8f }, 0.2f },
    { { 0.8f, 0.9f, 1.0f, 0.9f, 0.8f }, { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, 0.5f },
    { { 0.8f, 0.9f, 1.0f, 0.9f, 0.8f }, { 0.9f, 0.9f, 1.0f, 0.9f, 0.9f }, 0.6f },
    { { 0.8f, 0.9f, 1.0f, 1.1f, 1.2f }, { 0.9f, 0.9f, 1.0f, 1.0f, 1.1f }, 1.0f },
    { { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, 1.0f }
};

// how the pad shakes on each material
RUMBLE rumble[12] = {
    { 24, 24 }, { 32, 24 }, { 16, 63 }, { 0, 63 }, { 40, 63 }, { 63, 8 }, { 0, 48 }, { 32, 0 }, { 63, 63 }, { 32, 32 }, { 63, 32 }, { 0, 0 }
};

// the vehicles' top speeds in metres a second. The factor turns miles an hour into them
f32 gVehicleTopSpeed[18] = {
    107.0f * 0.4470278f, 104.0f * 0.4470278f, 105.0f * 0.4470278f, 112.0f * 0.4470278f, 106.0f * 0.4470278f, 110.0f * 0.4470278f,
    109.0f * 0.4470278f, 108.0f * 0.4470278f, 109.0f * 0.4470278f, 112.0f * 0.4470278f, 111.0f * 0.4470278f, 107.0f * 0.4470278f,
    110.0f * 0.4470278f, 108.0f * 0.4470278f, 100.0f * 0.4470278f, 105.0f * 0.4470278f, 90.0f * 0.4470278f, 95.0f * 0.4470278f
};

f32 timePassed;
sVec3 gDbgFTForces[4];
sVec3 gDbgForceError;
sVec3 gDbgTorqueError;

static void CarPhysicsBodyCollision(sVehiclePhysics *pVehPhys, f32 timeSlice, bool Player);
static void ApplyForceTorque(sVehiclePhysics *pVehPhys, sVec3 *pWorldForce, sVec3 *pBodyTorque);

/*
================
DamageToTyres

Adds damage to one wheel's tyre and raises the vehicle's tyre damage level to match.
Plays a damage sound during a race when the level crosses a quarter
================
*/
void DamageToTyres(sVehiclePhysics *pV, u32 i, f32 fD)
{
    s32 oldDamLvl;

    if (!pV->uDamagable) {
        return;
    }

    if (pV->wheel[i].damTyres > pV->damLevelTyres) {
        pV->wheel[i].damTyres = pV->damLevelTyres;
    }

    if (pV->wheel[i].damCount[0]) {
        return;
    }

    if (gGameVar.countDownStartUS || pV->bRepairing || fD == 0.0f) {
        return;
    }

    oldDamLvl = (s32) (pV->damLevelTyres * 4.0f);

    pV->wheel[i].damTyres += fD;
    pV->wheel[i].damTyres = CapMe(pV->wheel[i].damTyres, 1.0f);

    if (pV->wheel[i].damTyres > pV->damLevelTyres) {
        pV->damLevelTyres = pV->wheel[i].damTyres;
    }
    if ((s32) (pV->damLevelTyres * 4.0f) <= oldDamLvl) {
        return;
    }

    if (gGameVar.mode == GAME_MODE_RACE) {
        SndOneShotPlay(gSoundVar.gameplayBank, 7);
    }
}

/*
================
DamageToSteering

Adds damage to one wheel's steering with a cooldown and raises the vehicle's steering damage level to match.
Does nothing on bikes, and plays a damage sound during a race when the level crosses a quarter
================
*/
void DamageToSteering(sVehiclePhysics *pV, u32 i, f32 fD)
{
    s32 oldDamLvl;

    if (!pV->uDamagable) {
        return;
    }

    if (pV->wheel[i].damSteering > pV->damLevelSteering) {
        pV->wheel[i].damSteering = pV->damLevelSteering;
    }

    if (pV->wheel[i].damCount[1] || pV->nVehType == nVehBike) {
        return;
    }

    if (gGameVar.countDownStartUS || pV->bRepairing || fD == 0.0f) {
        return;
    }

    oldDamLvl = (s32) (pV->damLevelSteering * 4.0f);

    pV->wheel[i].damSteering += fD;
    pV->wheel[i].damSteering = CapMe(pV->wheel[i].damSteering, 1.0f);
    pV->wheel[i].damCount[1] = 50;

    if (pV->wheel[i].damSteering > pV->damLevelSteering) {
        pV->damLevelSteering = pV->wheel[i].damSteering;
    }
    if ((s32) (pV->damLevelSteering * 4.0f) <= oldDamLvl) {
        return;
    }

    if (gGameVar.mode == GAME_MODE_RACE) {
        SndOneShotPlay(gSoundVar.gameplayBank, 7);
    }
}

/*
================
DamageToSuspension

Adds damage to one wheel's suspension with a cooldown and raises the vehicle's shock damage level to match.
Plays a damage sound during a race when the level crosses a quarter
================
*/
void DamageToSuspension(sVehiclePhysics *pV, u32 i, f32 fD)
{
    s32 oldDamLvl;

    if (!pV->uDamagable) {
        return;
    }

    if (pV->wheel[i].damSuspension > pV->damLevelShocks) {
        pV->wheel[i].damSuspension = pV->damLevelShocks;
    }

    if (pV->wheel[i].damCount[2]) {
        return;
    }

    if (gGameVar.countDownStartUS || pV->bRepairing || fD == 0.0f) {
        return;
    }

    oldDamLvl = (s32) (pV->damLevelShocks * 4.0f);

    pV->wheel[i].damSuspension += fD;
    pV->wheel[i].damSuspension = CapMe(pV->wheel[i].damSuspension, 1.0f);
    pV->wheel[i].damCount[2] = 100;

    if (pV->wheel[i].damSuspension > pV->damLevelShocks) {
        pV->damLevelShocks = pV->wheel[i].damSuspension;
    }
    if ((s32) (pV->damLevelShocks * 4.0f) <= oldDamLvl) {
        return;
    }

    if (gGameVar.mode == GAME_MODE_RACE) {
        SndOneShotPlay(gSoundVar.gameplayBank, 7);
    }
}

/*
================
DamageToEngine

Adds damage to the vehicle's engine and caps it at 1.
Plays a damage sound during a race when the level crosses a quarter
================
*/
void DamageToEngine(sVehiclePhysics *pV, f32 fD)
{
    s32 oldDamLvl;

    if (!pV->uDamagable) {
        return;
    }

    if (pV->damCount) {
        return;
    }

    if (gGameVar.countDownStartUS || pV->bRepairing || fD == 0.0f) {
        return;
    }

    oldDamLvl = (s32) (pV->damLevelEngine * 4.0f);

    pV->damLevelEngine += fD;
    pV->damLevelEngine = CapMe(pV->damLevelEngine, 1.0f);

    if ((s32) (pV->damLevelEngine * 4.0f) <= oldDamLvl) {
        return;
    }

    if (gGameVar.mode == GAME_MODE_RACE) {
        SndOneShotPlay(gSoundVar.gameplayBank, 7);
    }
}

/*
================
VehCalcDamage

Applies engine and steering damage from the vehicle's current body collision force and impact position
================
*/
void VehCalcDamage(sVehiclePhysics *pV)
{
    if (pV->fBodyCollisionForceMagnitude > 1000000.0f && pV->vBodyCollisionPosition.z > pV->axlelength * 0.5f) {
        DamageToEngine(pV, 0.25001f);
    }

    if (pV->fBodyCollisionForceMagnitude > 500000.0f) {
        if (pV->vBodyCollisionPosition.z > 0.0f) {
            if (pV->vBodyCollisionPosition.x < 0.0f) {
                DamageToSteering(pV, 0, gDAMsteerImpact);
            } else {
                DamageToSteering(pV, 1, gDAMsteerImpact);
            }
        } else {
            if (pV->vBodyCollisionPosition.x < 0.0f) {
                DamageToSteering(pV, 2, gDAMsteerImpact);
            } else {
                DamageToSteering(pV, 3, gDAMsteerImpact);
            }
        }
    }
}

/*
================
PointMassResetsForHappyPeople

Resets a vehicle's point masses from a position and Y-axis yaw angle, then sets every body and wheel point mass to the given velocity
================
*/
void PointMassResetsForHappyPeople(sVehiclePhysics *pV, f32 x, f32 y, f32 z, f32 ang, sVec3 *pVelocity)
{
    u32 i;
    sMat33 mat;

    Mat33_SetRotYFloat(&mat, ang);

    PointMassResets(pV, x, y, z, &mat);

    for (i = 0; i < 4; i++) {
        sWheel *pW = &pV->wheel[i];    // our name

        pW->pmBody.vVelocity = *pVelocity;
        pW->pmWheel.vVelocity = *pVelocity;
    }
}

/*
================
PointMassResets

Resets all four body and wheel point masses from a position and orientation matrix, clears wheel spin and contact state,
and resets the rigid body and springs
================
*/
void PointMassResets(sVehiclePhysics *pV, f32 x, f32 y, f32 z, sMat33 *mat)
{
    sVec3 v;
    sVec3 r;
    sVec3 w;
    u32 i;

    for (i = 0; i < 4; i++) {
        w = v = pV->vBodyPosFromSkel4PMs[i];
        Vec3_MulMat(&r, &v, mat);
        v.y += pV->fSusLength * 0.75f;
        Vec3_MulMat(&w, &v, mat);
        PointMassReset(&pV->wheel[i].pmBody, w.x + x, w.y + y, w.z + z, pV->fBodyMass, 0.5f, pV->Body.fAirResistance * 0.25f);
        PointMassReset(&pV->wheel[i].pmWheel, r.x + x, r.y + y, r.z + z, pV->fWheelMass, pV->fWheelRadius4PMs[i],
                pV->Body.fAirResistance * 0.25f);

        pV->wheel[i].wheelRadVel = 0.0f;
        pV->wheel[i].wheelRad = 0.0f;
        pV->wheel[i].ground = false;
        pV->wheel[i].pmWheel.bContact = false;
    }

    pV->engine.fRPS = 0.0f;
    RigidBodyFillDataFromPointMasses(pV, 0.01f);
    SpringResets(pV);
    SpringSuspensionResets(pV, 6, pV->susKS, pV->susKD);
}

/*
================
Vector_Set

Sets a horizontal vector from a heading in radians and a length
================
*/
void Vector_Set(sVec3 *pD1, f32 dir, f32 mag)
{
    pD1->x = sinf(dir) * mag;
    pD1->y = 0.0f;
    pD1->z = cosf(dir) * mag;
}

/*
================
Vec3_DirectionY

The angle of a vector in the XZ plane, in radians
================
*/
f32 Vec3_DirectionY(sVec3 *pD1)
{
    return Math_ATan2(pD1->x, pD1->z);
}

/*
================
Vec3_DirectionX

The angle of a vector in the ZY plane, in radians
================
*/
f32 Vec3_DirectionX(sVec3 *pD1)
{
    return Math_ATan2(pD1->z, pD1->y);
}

/*
================
Vec3_DirectionZ

The angle of a vector in the YX plane, in radians
================
*/
f32 Vec3_DirectionZ(sVec3 *pD1)
{
    return Math_ATan2(pD1->y, pD1->x);
}

/*
================
Vec3_Mag

The length of a vector
================
*/
f32 Vec3_Mag(sVec3 *pVec)
{
    f32 len = Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);

    return len;
}

/*
================
Qtn_To_AngleAxis

Converts a unit quaternion into an angle-axis rotation
================
*/
void Qtn_To_AngleAxis(sAa *pA, sQtn *pQ)
{
    f32 tw;

    tw = acosf(pQ->w) * 2.0f;
    tw = sinf(tw / 2.0f);
    pA->x = pQ->x / tw;
    pA->y = pQ->y / tw;
    pA->z = pQ->z / tw;
    pA->a = acosf(pQ->w) * 2.0f;
}

/*
================
Qtn_GetBodyXAxisVector

The body's local X axis in world space
================
*/
sVec3 Qtn_GetBodyXAxisVector(sRigidBody *pB)
{
    sVec3 v;
    sVec3 v2;

    v.x = 1.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    Vec3_MulMat(&v2, &v, &pB->mOrientation);

    return v2;
}

/*
================
Qtn_GetBodyYAxisVector

The body's local Y axis in world space
================
*/
sVec3 Qtn_GetBodyYAxisVector(sRigidBody *pB)
{
    sVec3 v;
    sVec3 v2;

    v.x = 0.0f;
    v.y = 1.0f;
    v.z = 0.0f;
    Vec3_MulMat(&v2, &v, &pB->mOrientation);

    return v2;
}

/*
================
Qtn_GetBodyZAxisVector

The body's local Z axis in world space
================
*/
sVec3 Qtn_GetBodyZAxisVector(sRigidBody *pB)
{
    sVec3 v;
    sVec3 v2;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 1.0f;
    Vec3_MulMat(&v2, &v, &pB->mOrientation);

    return v2;
}

/*
================
Qtn_GetBodyXAxisDir

The Z Euler angle of a rigid body's inverse orientation matrix, in radians
================
*/
f32 Qtn_GetBodyXAxisDir(sRigidBody *pB)
{
    sVec3 v;

    Mat33_ToEulerAcc(&v.x, &v.y, &v.z, &pB->mOrientationInverse);

    return v.z;
}

/*
================
Qtn_GetBodyYAxisDir

The heading in the XZ plane of a rigid body's local Z axis, in radians
================
*/
f32 Qtn_GetBodyYAxisDir(sRigidBody *pB)
{
    sVec3 v;
    sVec3 v2;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 1.0f;
    Qtn_RotVec(&v2, &pB->qOrientation, &v);

    return Vec3_DirectionY(&v2);
}

/*
================
MidPoint

Linearly interpolates between y1 and y2 by dist
================
*/
f32 MidPoint(f32 y1, f32 y2, f32 dist)
{
    return y1 + (y2 - y1) * dist;
}

/*
================
Cubic_Interpolate

Interpolates between v1 and v2 at x with a cubic curve, which the points beside them, v0 and v3, shape
================
*/
f32 Cubic_Interpolate(f32 v0, f32 v1, f32 v2, f32 v3, f32 x)
{
    f32 P;
    f32 Q;
    f32 R;

    P = (v3 - v2) - (v0 - v1);
    Q = (v0 - v1) - P;
    R = v2 - v0;

    return P * x * x * x + Q * x * x + R * x + v1;
}

/*
================
Power2Torque

Converts engine power at a given RPM into torque, or 0 if RPM is 0
================
*/
f32 Power2Torque(f32 power, f32 rpm)
{
    power *= 9543.0f;
    if (rpm != 0.0f) {
        power /= rpm;
    } else {
        power = 0.0f;
    }

    return power;
}

/*
================
Torque2Power

Converts engine torque at a given RPM into power
================
*/
f32 Torque2Power(f32 torque, f32 rpm)
{
    torque *= rpm;
    torque /= 9543.0f;

    return torque;
}

/*
================
PowerTorque2RPM

Finds the engine RPM from power and torque, or 0 if torque is 0
================
*/
f32 PowerTorque2RPM(f32 power, f32 torque)
{
    power *= 9543.0f;
    if (torque != 0.0f) {
        power /= torque;
    } else {
        power = 0.0f;
    }

    return power;
}

/*
================
RPM2RPS

Converts revolutions per minute to revolutions per second
================
*/
f32 RPM2RPS(f32 RPM)
{
    return RPM / 60.0f;
}

/*
================
RPM2Power

The engine's power at a speed. The vehicle's curve has a value for each 1,000 revolutions a minute; between two of them the curve is smooth
================
*/
f32 RPM2Power(sVehiclePhysics *pV, f32 fRpm)
{
    s32 div;

    div = (s32) (fRpm / 1000.0f);
    fRpm -= div * 1000;

    return Cubic_Interpolate(pV->engine.fHPcurve[div], pV->engine.fHPcurve[div + 1],
            pV->engine.fHPcurve[div + 2], pV->engine.fHPcurve[div + 3], fRpm / 1000.0f);
}

/*
================
VehIntoGear

Puts a vehicle that stands in neutral into first gear, or into reverse when the player brakes
================
*/
void VehIntoGear(sVehiclePhysics *pV)
{
    if (pV->gear == 0 && pV->engine.gearNewGear == 0) {
        if (pV->engine.fInputAccel < 0.0f) {
            pV->engine.gearNewGear = -1;
        } else {
            pV->engine.gearNewGear = 1;
        }
        pV->engine.gearChangeTick = 1;
        pV->uStartLineGoGoGo = 0;
    }
}

/*
================
VehStartWheelsFromRPS

Lets the wheels spin with the engine: at half its speed on a car, a fifth on a truck, two fifths on a bike
================
*/
void VehStartWheelsFromRPS(sVehiclePhysics *pV)
{
    u32 i;    // our name

    if (pV->nVehType == nVehCar) {
        for (i = 0; i < 4; i++) {
            pV->wheel[i].wheelRadVel = pV->engine.fRPS * 0.5f;
        }
    } else if (pV->nVehType == nVehTruck) {
        for (i = 0; i < 4; i++) {
            pV->wheel[i].wheelRadVel = pV->engine.fRPS * 0.2f;
        }
    } else {
        for (i = 0; i < 4; i++) {
            pV->wheel[i].wheelRadVel = pV->engine.fRPS * 0.4f;
        }
    }
}

/*
================
Speed2SteerReduce

How far the wheels turn at a speed. The vehicle's table has a value for each 8 metres a second; between two of them the curve is smooth
================
*/
f32 Speed2SteerReduce(sVehiclePhysics *pV, f32 fSpeed)
{
    s32 div;
    f32 fDif;

    fDif = fSpeed / 8.0f;
    div = fDif;
    fDif -= div;
    div = MIN(div, 8);

    return Cubic_Interpolate(pV->fSpeed2SteerCap[div], pV->fSpeed2SteerCap[div], pV->fSpeed2SteerCap[div + 1], pV->fSpeed2SteerCap[div + 1], fDif);
}

/*
================
VehBodyOrientate

Puts a body upright and turns it to an angle around the vertical axis, then works out what follows from its position and velocity
================
*/
void VehBodyOrientate(sRigidBody *pB, f32 ang)
{
    Qtn_FromEuler(&pB->qOrientation, 0.0f, ang, 0.0f);
    Qtn_ToMat(&pB->mOrientation, &pB->qOrientation);
    pB->qOrientationInverse = pB->qOrientation;
    Qtn_Inv(&pB->qOrientationInverse);
    Qtn_ToMat(&pB->mOrientationInverse, &pB->qOrientationInverse);
    Qtn_ToMat(&pB->mOrientation, &pB->qOrientation);
    Vec3_MulMat(&pB->vVelocityBody, &pB->vVelocity, &pB->mOrientationInverse);
    Vec3_MulMat(&pB->vAccelerationBody, &pB->vAcceleration, &pB->mOrientationInverse);
    pB->fDirection = Vec3_DirectionY(&pB->vVelocity);
    pB->fRelativeFacing = Vec3_DirectionY(&pB->vVelocityBody);
    pB->fFacing = pB->fDirection - pB->fRelativeFacing;
}

/*
================
VehCreateData

Does nothing in the release
================
*/
void VehCreateData(sVehiclePhysics *pV)
{
}

f32 gSlowWheels = 0.01f;

/*
================
VehEngineEngine

Works out how fast the engine turns, and its power and torque. In gear it follows the wheels, in neutral it runs free. Too many revs damage it
================
*/
void VehEngineEngine(sVehiclePhysics *pV, f32 timeSlice)
{
    f32 f, fWheelRPS;
    f32 dif, fcc;
    u32 i;
    f32 inv2pi;
    f32 tor[3];    // unused in the original as well

    f = pV->engine.fFriction;
    if (pV->gearratio != 0.0f) {
        f *= pV->gearratio;
    }

    fWheelRPS = 0.0f;
    if (pV->gearratio != 0.0f) {
        inv2pi = 1.0f / (2.0f * PI);
        for (i = 0; i < pV->noOfWheels; i++) {
            dif = pV->rearaxleratio * pV->fGearRatioScale * pV->gearratio * pV->fCornerTorque[i] * inv2pi;
            fWheelRPS += pV->wheel[i].wheelRadVel * dif;
        }

        if (pV->uWheelsOnGround) {
            if (pV->uStartLineGoGoGo) {
                pV->uStartLineGoGoGo--;
            } else {
                pV->engine.fRPS -= (pV->engine.fRPS - fWheelRPS) * 0.5f;
            }
        } else {
            for (i = 0; i < pV->noOfWheels; i++) {
                pV->wheel[i].wheelRadVel *= 0.99f;
            }
        }
    }

    // friction can stop the engine, but not turn it the other way round
    f = CapMe(f, fabsf(pV->engine.fRPS / timeSlice));

    fcc = pV->engine.fCC * 2500.0f / pV->Body.fMass;
    if (fcc > 3000.0f) {
        fcc = 3000.0f;
    }
    if (pV->Body.vVelocityBody.z < 0.0f) {
        f = -f;
    }

    pV->engine.fAccel = 0.0f;
    if (pV->uWheelsOnGround == 0) {
        if (pV->acceleration > 0.0f) {
            pV->engine.fAccel = pV->engine.fCC * pV->acceleration * 0.1f;
        } else {
            pV->engine.fAccel = -fabsf(f);
        }
    } else if (pV->uStartLineGoGoGo) {
        pV->engine.fAccel = -fabsf(f * 0.333f);
    } else if (pV->gearratio != 0.0f) {
        pV->engine.fAccel = fcc * pV->acceleration * 0.01f - f;
    } else if (pV->engine.uGearing == 0) {
        if (pV->acceleration > 0.0f) {
            pV->engine.fAccel = fcc * pV->acceleration * 0.15f - f;
        } else {
            pV->engine.fAccel = -fabsf(f);
        }
    } else {
        if (pV->acceleration >= 0.0f) {
            if (pV->gear == 0) {
                pV->engine.fAccel = fcc * pV->acceleration * 0.15f - fabsf(f);
            } else {
                pV->engine.fAccel = fcc * pV->acceleration * 0.08f - fabsf(f);
            }
        } else {
            pV->engine.fAccel = -fabsf(f);
        }
    }

    pV->engine.fRPS += pV->engine.fAccel * timeSlice;

    // the highest speed trembles a little
    if (pV->nVehType == nVehBike) {
        f = pV->engine.fGearDamage + 2000.0f;
    } else {
        f = pV->engine.fGearDamage + 3000.0f - 600.0f;
    }
    f = CapMe(f, 10000.0f);
    f *= 0.01667f;
    f += RandomGetRange2(0, 20);
    if (pV->engine.fRPS < 1.0f) {
        pV->engine.fRPS = 1.0f;
    }
    if (pV->engine.fRPS > f) {
        pV->engine.fRPS = f;
    }

    f = pV->engine.fRPS * 60.0f;
    if (pV->gearratio != 0.0f) {
        pV->fEnginePower = RPM2Power(pV, f);
    } else {
        pV->fEnginePower = 0.0f;
    }
    pV->fEngineTorque = Power2Torque(pV->fEnginePower, f);
    pV->enginerpm = pV->engine.fRPS * 60.0f;

    if (pV->nVehType == nVehBike) {
        f = 2000.0f;
    } else {
        f = 1500.0f;
    }
    if (pV->enginerpm > pV->engine.fGearDamage + f) {
        pV->revFxCount = 85;
        if (gCameraVar.numCamerasActive < 2) {
            if (pV->damCount == 0) {
                pV->damCount = 100;
            } else if (pV->damCount == 1) {
                pV->damCount = 0;
            }
            DamageToEngine(pV, 0.1001f);
        }
    }

    // a damaged engine loses up to three quarters of its torque, in four steps
    f = 1.0f - (s32) (pV->damLevelEngine * 4.0f) * 0.25f;
    if (pV->uDamagable) {
        pV->fEngineTorque = f * pV->fEngineTorque * 0.75f + pV->fEngineTorque * 0.25f;
    }
    pV->engine.struggle = false;
}

f32 KIN_COEF = 1.0f;
f32 STATIC_COEF = 1.1f;
f32 STATIC_THRESHOLD = 0.5f;
f32 KINETIC_THRESHOLD = 7.0f;
f32 MID_THRESHOLD = 1.0f;
f32 MID_COEF = 0.25f;

f32 gCarForceDown = 500.0f;
f32 gCarFtDiv = 3.0f;
f32 gCarFtSlowDiv = 5.0f;
f32 gBikeForceDown = 500.0f;
f32 gBikeFtDiv = 6.0f;
f32 gTruckForceDown = 400.0f;
f32 gTruckFtDiv = 12.0f;
f32 gTruckSlowFtDiv = 20.0f;

/*
================
VehTribology

The grip of one wheel: works out how fast its tyre slips over the ground, the friction from that, and what the friction does to the wheel and to the
body above it. Then turns the wheel by one time step
================
*/
void VehTribology(sVehiclePhysics *pV, u32 i, f32 timeSlice)
{
    sPointMass *pmB, *pmW;
    f32 f, fVP, fN, fT, fF;
    sVec3 vel, vVP, vUP;
    sVec3 vW, vFF;
    f32 fDamageGrip, fPressureGrip, fCompoundGrip, fTotalGrip;
    MATperformance *mp;

    mp = &MATp[pV->wheel[i].pmWheel.sMatD.CMatR];
    fDamageGrip = 1.0f - pV->wheel[i].damTyres * 0.2f;
    pV->wheel[i].fTemp[2] = fPressureGrip = mp->pressure[pV->uTyrePressure];
    pV->wheel[i].fTemp[3] = fCompoundGrip = mp->compound[pV->uTyreCompound];
    fTotalGrip = pV->wheel[i].pmWheel.sMatD.fCurrentGrip * pV->wheel[i].fGrip * fDamageGrip * fPressureGrip * fCompoundGrip;

    pmB = &pV->wheel[i].pmBody;
    pmW = &pV->wheel[i].pmWheel;
    pmB->sMatD.fOVerRideFriction = 0.0f;
    pmW->sMatD.fOVerRideFriction = 0.0f;

    // how fast the tyre moves over the ground, without the part that goes up or down
    Vec3_ScaleCopy(&vel, (sVec3 *) &pmW->mOrientation.Zx, -pV->wheel[i].wheelRadVel * pV->fWheelRadius4PMs[i]);
    Vec3_AddEq(&vel, &pmB->vVelocity);
    f = Vec3_Dot(&pmW->vNorm, &vel);
    Vec3_ScaleCopy(&vUP, &pmW->vNorm, f);
    Vec3_Sub(&vVP, &vel, &vUP);
    fT = Vec3_Len(&vVP);
    fVP = fT;

    // the weight on the wheel
    Vec3_Zero(&vW);
    if (pV->nVehType == nVehBike) {
        vW.y = gBikeForceDown * 9.80665f;
    } else if (pV->nVehType == nVehTruck) {
        if (pV->Body.fSpeed < 3.0f) {
            vW.y = 200.0f * 9.80665f;
        } else {
            vW.y = gTruckForceDown * 9.80665f;
        }
    } else {
        vW.y = gCarForceDown * 9.80665f;
    }

    f = pmW->vNorm.y;
    if (pV->wheel[i].pmWheel.sMatD.CMatR == COLMAT_SAND_COMPACT >> 2 && (gGameVar.level == 6 || gGameVar.level == 8)) {
        // sand in two of the levels: a slope takes away grip early, and the wheels spin less
        if (pV->Body.fSpeed != 0.0f && pV->wheel[i].ground && pV->wheel[i].wheelRadVel / pV->Body.fSpeed > 4.0f) {
            pV->wheel[i].wheelRadVel *= 0.98f;
        }
        f *= f * f * f * f * f;
        fN = (1.0f - f) * 1.5f;
        pmB->sMatD.fOVerRideFriction = fN;
        pmW->sMatD.fOVerRideFriction = fN;
    } else if (f < 0.5f) {
        // too steep to hold on
        fN = CapMe(pV->Body.fSpeed, 10.0f) * f;
        pmB->sMatD.fOVerRideFriction = fN;
        pmW->sMatD.fOVerRideFriction = fN;
        pV->wheel[i].wheelRadVel *= 0.95f;
        f = 0.0f;
    }

    fN = vW.y * f;
    if (fN < 0.0f || !pmW->bContact) {
        fN = 0.0f;
    }

    pV->wheel[i].fTemp[0] = fT;
    pV->wheel[i].fSkidiness = fabsf(fT) - STATIC_THRESHOLD;
    if (pV->wheel[i].fSkidiness < 0.0f) {
        pV->wheel[i].fSkidiness = 0.0f;
    }
    if (gGameVar.countDownStartUS == 0) {
        pV->wheel[i].fStateSkid = pV->wheel[i].fStateSlide = pV->wheel[i].fStateSlip = fT;
    }

    if (fabsf(fT) > STATIC_THRESHOLD || pmW->fVelocityMag > 4.0f) {
        // the tyre slides
        if (pV->handbrake && pV->wheel[i].bFb) {
            if (pV->nVehType == nVehBike) {
                f = KIN_COEF * 4.0f;
            } else if (pV->nVehType == nVehTruck) {
                f = (2.0f - fabsf(pV->sBikeTurn) / 64.0f) * KIN_COEF;
            } else {
                f = KIN_COEF * 0.5f;
            }
        } else {
            if (fabsf(fT) > MID_THRESHOLD || pmW->fVelocityMag > 4.0f) {
                f = (fabsf(fT) - MID_THRESHOLD) / (KINETIC_THRESHOLD - MID_THRESHOLD) * (KIN_COEF - MID_COEF) + MID_COEF;
                pV->wheel[i].bFriction = 2;
            } else {
                f = (fabsf(fT) - STATIC_THRESHOLD) / (MID_THRESHOLD - STATIC_THRESHOLD) * (MID_COEF - STATIC_COEF) + STATIC_COEF;
                pV->wheel[i].bFriction = 1;
            }
            if (fT < 0.0f) {
                f = -f;
            }
        }
        fF = f * fN * fTotalGrip;
    } else {
        // it holds
        if (pV->handbrake) {
            if (pV->nVehType == nVehBike) {
                if (pV->wheel[i].bFb) {
                    f = 4.0f;
                } else {
                    f = fT / STATIC_THRESHOLD;
                }
            } else if (pV->nVehType == nVehTruck) {
                f = 2.0f - fabsf(pV->sBikeTurn) / 64.0f;
            } else {
                if (pV->wheel[i].bFb) {
                    f = 0.5f;
                } else {
                    f = fT / STATIC_THRESHOLD;
                }
            }
        } else {
            f = fT / STATIC_THRESHOLD;
        }
        fF = STATIC_COEF * f * fN * fTotalGrip;
        pV->wheel[i].bFriction = 0;
    }

    // the friction works against the slip
    if (fT == 0.0f) {
        fVP = 0.001f;
    }
    Vec3_ScaleCopy(&vFF, &vVP, -fF / fVP);

    // the part along the wheel turns it
    fT = Vec3_Dot(&vFF, (sVec3 *) &pmW->mOrientation.Zx);
    if (pV->nVehType == nVehCar) {
        if (pV->Body.fSpeed < 3.0f) {
            fT /= gCarFtSlowDiv;
        } else {
            fT /= gCarFtDiv;
        }
    } else if (pV->nVehType == nVehTruck) {
        if (pV->Body.fSpeed < 3.0f) {
            fT /= gTruckSlowFtDiv;
        } else {
            fT /= gTruckFtDiv;
        }
    } else if (pV->nVehType == nVehBike) {
        fT /= gBikeFtDiv;
    } else {
        fT /= 3.0f;
    }

    // the wheel and the body above it share the force by their masses. The body gets only what is level with it
    Vec3_Scale(&vFF, 1.0f / (pmW->fMass + pmB->fMass));
    Vec3_ScaleAdd(&pmW->vForces, &vFF, pmW->fMass);
    f = Vec3_Dot(&vFF, (sVec3 *) &pV->Body.mOrientation.Yx);
    Vec3_ScaleAdd(&vFF, (sVec3 *) &pV->Body.mOrientation.Yx, -f);
    Vec3_ScaleAdd(&pmB->vForces, &vFF, pmB->fMass);

    if (pV->bBraking || pV->handbrake) {
        if (pV->wheel[i].pmWheel.fVelocityMag > 18.0f || gGameVar.difficulty == GAME_DIFFICULTY_HARD) {
            if (fVP > 17.0f) {
                DamageToTyres(pV, i, 0.002f / fCompoundGrip * mp->damagePercentage);
            }
        }
    }

    pV->wheel[i].wheelRadTorque = pV->fCornerPower4PMs[i] - fT;
    pV->wheel[i].wheelRadAcc = pV->wheel[i].wheelRadTorque / pV->wheel[i].fInertia;
    pV->wheel[i].wheelRadVel += pV->wheel[i].wheelRadAcc * timeSlice;
    pV->wheel[i].oldWheelRad = pV->wheel[i].wheelRad;
    pV->wheel[i].wheelRad += pV->wheel[i].wheelRadVel * timeSlice;
    if (pV->wheel[i].wheelRad >= 2.0f * PI) {
        pV->wheel[i].wheelRad -= 2.0f * PI;
    }
    if (pV->wheel[i].wheelRad < 0.0f) {
        pV->wheel[i].wheelRad += 2.0f * PI;
    }
}

/*
================
Vec3_ZeroXZ

Sets a vector's horizontal part to 0
================
*/
void Vec3_ZeroXZ(sVec3 *pV)
{
    pV->x = 0.0f;
    pV->z = 0.0f;
}

/*
================
Vec3_ScaleXZ

Multiplies a vector's horizontal part by a number
================
*/
void Vec3_ScaleXZ(sVec3 *pV, f32 s)
{
    pV->x *= s;
    pV->z *= s;
}

static float gAngVelDampingLow = 0.003f;
static float gAngVelDampingHigh = 0.02f;
static float gAngVelDampingMax = 0.5f;
static f32 gAngVelDampingThreshold = 2.0f;
static f32 gAngVelDampingBigThreshold = 8.0f;

/*
================
RigidBodyFillDataFromPointMasses

Works out the body of a vehicle from the four point masses at its corners: how it stands, its place, velocity, acceleration and rotation. Then pulls
the point masses back onto one plane, turns those of the wheels to where they steer, and damps the rotation
================
*/
void RigidBodyFillDataFromPointMasses(sVehiclePhysics *pV, f32 timeSlice)
{
    u32 i, iD;
    sRigidBody *pB;
    f32 f;
    sVec3 v, v2, v3, v4;
    sVec3 vF, vLR, vC;
    sMat33 m, m2;
    sVec3 vW[4];    // unused in the original as well

    pB = &pV->Body;

    // the axes: forwards from the back to the front masses, sideways between the two at the back, and up from these two
    Vec3_Sub(&v, &pV->wheel[0].pmBody.vPosition, &pV->wheel[2].pmBody.vPosition);
    Vec3_Sub(&v2, &pV->wheel[1].pmBody.vPosition, &pV->wheel[3].pmBody.vPosition);
    Vec3_Add(&vF, &v, &v2);
    Vec3_Normalise(&vF);
    Vec3_Sub(&vLR, &pV->wheel[3].pmBody.vPosition, &pV->wheel[2].pmBody.vPosition);
    if (pV->nVehType == nVehBike && pV->Body.fTilt < 0.7f && pV->Body.fLean < 0.7f && !pV->bOffBike) {
        vLR.y = 0.0f;
    }
    Vec3_Normalise(&vLR);
    Vec3_Cross(&vC, &vLR, &vF);
    Vec3_Normalise(&vC);
    Vec3_Cross(&vF, &vC, &vLR);
    Vec3_Normalise(&vF);
    Mat33_SetFromVec3(&m, &vLR, &vC, &vF);

    pV->Body.mOrientation = m;
    Qtn_FromMat(&pB->qOrientation, &m);
    pB->qOrientationInverse = pB->qOrientation;
    Qtn_Inv(&pB->qOrientationInverse);
    Qtn_ToMat(&pB->mOrientationInverse, &pB->qOrientationInverse);

    // the velocity and the acceleration are the means of the four
    Vec3_Zero(&v);
    Vec3_Zero(&v2);
    for (i = 0; i < 4; i++) {
        Vec3_ScaleAdd(&v, &pV->wheel[i].pmBody.vAcceleration, 0.25f);
        Vec3_ScaleAdd(&v2, &pV->wheel[i].pmBody.vVelocity, 0.25f);
    }
    pB->vOldAcceleration = pB->vAcceleration;
    pB->vAcceleration = v;
    pB->vVelocity = v2;
    if (pV->bAllStop == true) {
        if (pV->acceleration == 0.0f || pV->gear == 0) {
            Vec3_Zero(&pB->vVelocity);
        }
    }
    pB->fAccelDiff = fabsf(Vec3_Len(&pB->vAcceleration) - Vec3_Len(&pB->vOldAcceleration));
    Vec3_MulMat(&pB->vAccelerationBody, &pB->vAcceleration, &pB->mOrientationInverse);
    Vec3_MulMat(&pB->vVelocityBody, &pB->vVelocity, &pB->mOrientationInverse);

    // the speed to show is the mean of the last eight
    pB->fSpeed = Vec3_Len(&pB->vVelocity);
    pB->fSpeedVisList[pB->uSpeedPnt & 7] = pB->fSpeed;
    pB->fSpeedVisListXZ[pB->uSpeedPnt & 1] = Vec3_LenXZ(&pB->vVelocity);
    pB->uSpeedPnt++;
    pB->fSpeedVis = 0.0f;
    for (i = 0; i < 8; i++) {
        pB->fSpeedVis += pB->fSpeedVisList[i] / 8.0f;
    }

    // the place, from one of the masses
    if (pV->nVehType == nVehBike) {
        iD = 0;
    } else {
        iD = 2;
    }
    pV->Body.vPosition = pV->wheel[iD].pmBody.vPosition;
    Qtn_FromMat(&pV->Body.qOrientation, &m);
    v = pV->wheel[iD].vCG2W;
    if (pV->nVehType == nVehBike) {
        v.x -= 0.25f;
    }
    v.y += pV->fBodyRenderHeight + pV->fSuspensionRenderHeight;
    Qtn_RotVec(&v, &pV->Body.qOrientation, &v);
    Vec3_SubEq(&pV->Body.vPosition, &v);

    // a force keeps each mass on the plane through the middle of the four
    Vec3_Add(&v, &pV->wheel[0].pmBody.vPosition, &pV->wheel[1].pmBody.vPosition);
    Vec3_Add(&v2, &pV->wheel[2].pmBody.vPosition, &pV->wheel[3].pmBody.vPosition);
    Vec3_AddEq(&v, &v2);
    Vec3_Scale(&v, 0.25f);
    for (i = 0; i < 4; i++) {
        Mat33_SetRotYFloat(&m2, pV->wheel[i].pmBody.fDir);
        Mat33_Mul(&pV->wheel[i].pmBody.mOrientation, &m, &m2);
        Mat33_Mul(&pV->wheel[i].pmWheel.mOrientation, &m, &m2);
        Vec3_Sub(&v2, &v, &pV->wheel[i].pmBody.vPosition);
        f = Vec3_Dot(&v2, &vC);
        f *= pV->wheel[i].pmBody.fMass / timeSlice / timeSlice;
        Vec3_ScaleAdd(&pV->wheel[i].pmBody.vForces, &vC, f);
        Vec3_ScaleCopy(&pV->wheel[i].pmBody.vLevellerChange, &vC, f);
    }

    // the angular momentum, for a unit of mass
    Vec3_Zero(&v);
    for (i = 0; i < 4; i++) {
        Vec3_Sub(&v2, &pV->wheel[i].pmBody.vPosition, &pB->vPosition);
        Vec3_Sub(&v3, &pV->wheel[i].pmBody.vVelocity, &pB->vVelocity);
        Vec3_Cross(&v4, &v2, &v3);
        Vec3_ScaleAdd(&v, &v4, 0.25f);
        pV->wheel[i].vPosDiff = v2;
        pV->wheel[i].pmBody.vAngularVelocity = v4;
        Vec3_Normalise(&v2);
        Vec3_Cross(&v4, &v4, &v2);
    }
    pB->vAngularVelocity = v;

    // the real angular velocity: how fast each mass goes round the middle, by its distance
    Vec3_Zero(&v);
    for (i = 0; i < 4; i++) {
        sVec3 w, vpdr, r, vel;
        float f;

        Vec3_Sub(&r, &pV->wheel[i].pmBody.vPosition, &pB->vPosition);
        Vec3_Sub(&vel, &pV->wheel[i].pmBody.vVelocity, &pB->vVelocity);
        Vec3_Cross(&w, &r, &vel);
        Vec3_Normalise(&w);
        Vec3_Cross(&vpdr, &w, &r);
        Vec3_Normalise(&vpdr);
        f = Vec3_Dot(&vel, &vpdr);
        f /= Vec3_Len(&r);
        Vec3_Scale(&w, f);
        Vec3_ScaleAdd(&v, &w, 0.25f);
    }
    pB->vRealWorldAngularVelocity = v;
    Vec3_MulMatTransp(&pB->vRealBodyAngularVelocity, &pB->vRealWorldAngularVelocity, &pB->mOrientation);

    // the damping: in the air by how fast it rolls, on the ground in three steps
    for (i = 0; i < 4; i++) {
        sVec3 r;
        f32 f, f2;

        pB->fRealWorldAngularVelocityMag = Vec3_Len(&pB->vRealWorldAngularVelocity);
        if (pV->uWheelsOnGround == 0) {
            f2 = fabsf(pB->vRealBodyAngularVelocity.z);
            if (f2 > 4.0f) {
                f = f2 * 0.1f;
            } else if (f2 > 1.0f) {
                f = f2 * 0.2f;
            } else if (f2 > 0.2f) {
                f = f2 * 0.3f;
            } else {
                if (pB->fRealWorldAngularVelocityMag > 4.0f) {
                    f = pB->fRealWorldAngularVelocityMag * 0.1f;
                } else {
                    f = pB->fRealWorldAngularVelocityMag * 0.05f;
                }
            }
            f = CapMe(f, 1.0f);
        } else {
            if (pB->fRealWorldAngularVelocityMag < gAngVelDampingThreshold) {
                f = gAngVelDampingLow;
            } else if (pB->fRealWorldAngularVelocityMag < gAngVelDampingBigThreshold) {
                f = gAngVelDampingHigh;
            } else {
                f = gAngVelDampingMax;
            }
        }
        Vec3_Sub(&r, &pV->wheel[i].pmBody.vPosition, &pB->vPosition);
        Vec3_Cross(&v, &r, &pB->vRealWorldAngularVelocity);
        Vec3_Scale(&v, f);
        Vec3_AddEq(&pV->wheel[i].pmBody.vVelocity, &v);
    }

    pB->fDirection = Vec3_DirectionY(&pB->vVelocity);
    pB->fRelativeFacing = Vec3_DirectionY(&pB->vVelocityBody);
    pB->fFacing = pB->fDirection - pB->fRelativeFacing;

    Mat33_ToEulerAcc(&v.x, &v.y, &v.z, &pB->mOrientationInverse);
    pB->fTiltOld = pB->fTilt;
    pB->fTilt = v.x;
    pB->fLean = v.z;
    pB->fTiltDeriv = (pB->fTilt - pB->fTiltOld) * 100.0f;
    if (pB->mOrientation.Yy < -0.1f) {
        pV->uOnRoof++;
    } else {
        pV->uOnRoof = 0;
    }

    pB->fOldVelocityMag = pB->fVelocityMag;
    pB->fVelocityMag = Vec3_Len(&pB->vVelocity);
}

/*
================
VehCalculateGear

Changes gears, by the player's buttons or by itself from the engine's speed, and works out what the pedals mean. engine.uMotion is 0 for driving on, 1
for braking and 2 for driving back; gear is -1 in reverse and 0 in neutral. While it changes the vehicle has no gear
================
*/
void VehCalculateGear(sVehiclePhysics *pV)
{
    GEARSTATE gearStatus;
    u32 gearChange;
    f32 gd;

    pV->gearout = false;
    pV->bBraking = false;

    if (pV->engine.uGearing) {
        // the player changes gears
        if (pV->bAllStop) {
            pV->engine.uMotion = 1;
        } else if (pV->acceleration >= 0.0f) {
            if (pV->gear == -1) {
                pV->engine.uMotion = 2;
            } else {
                pV->engine.uMotion = 0;
            }
        } else {
            pV->engine.uMotion = 1;
            pV->bBraking = true;
        }

        if (pV->gear == -2) {
            pV->gear = 0;
            pV->gearratioBeforeAdjustments = 0.0f;
            pV->engine.lastGear = 0;
        }

        if (pV->engine.uGearUp == 1) {
            pV->gearratioBeforeAdjustments = 0.0f;
            gearStatus = gGearOut;
            pV->gearout = gearStatus;
        }
        if (pV->engine.uGearUp == 2) {
            pV->engine.lastGear = pV->gear;
            pV->gear++;
            if (pV->gear > pV->gearcount - 1) {
                pV->gear = pV->engine.lastGear;
            }
            if (pV->gear == 0) {
                pV->gearratioBeforeAdjustments = 0.0f;
            } else {
                pV->gearratioBeforeAdjustments = pV->gears[pV->gear];
            }
            pV->gearFxCount = 85;
            pV->engine.uGearUp = 0;
            if (pV->engine.lastGear == 0) {
                VehStartWheelsFromRPS(pV);
            }
        }

        if (pV->engine.uGearDown == 1) {
            pV->gearratioBeforeAdjustments = 0.0f;
            gearStatus = gGearOut;
            pV->gearout = gearStatus;
        }
        if (pV->engine.uGearDown == 2) {
            pV->engine.lastGear = pV->gear;
            pV->gear--;
            if (pV->gear < -1) {
                pV->gear = pV->engine.lastGear;
            }
            if (pV->gear == 0) {
                pV->gearratioBeforeAdjustments = 0.0f;
            } else if (pV->gear == -1) {
                pV->gearratioBeforeAdjustments = pV->gears[0];
            } else {
                pV->gearratioBeforeAdjustments = pV->gears[pV->gear];
            }
            pV->gearFxCount = 85;
            pV->engine.uGearDown = 0;
        }
    } else {
        if (pV->bAllStop && pV->acceleration == 0.0f) {
            pV->engine.uMotion = 1;
            gearChange = 1;
        } else if (pV->acceleration >= 0.0f) {
            if (pV->gear != -1) {
                gearChange = 15;
                pV->engine.uMotion = 0;
            } else {
                pV->engine.uMotion = 1;
                gearChange = 1;
            }
        } else if (pV->acceleration < 0.0f && pV->Body.vVelocityBody.z <= 0.5f && pV->gear != 0) {
            pV->engine.uMotion = 2;
            gearChange = 1;
        } else {
            if (pV->acceleration != 0.0f && pV->gear != 0) {
                pV->bBraking = true;
            }
            pV->engine.uMotion = 1;
            gearChange = 1;
        }

        if (pV->gear == -2) {
            pV->gear = 0;
            pV->gearratioBeforeAdjustments = 0.0f;
            pV->engine.lastGear = 0;
            pV->uGearAccelScale = 45;
        }

        // choose another gear
        if (pV->engine.gearChangeTick == 0 && pV->gear != 0 && pV->uStartLineGoGoGo == 0) {
            if (pV->uWheelsOnGround || pV->uOnRoof > 100) {
                if (pV->engine.gearNoChangeTick) {
                    pV->engine.gearNoChangeTick--;
                }
                if (pV->enginerpm > pV->engine.fGearUp * pV->fGearUpScale && pV->engine.gearNoChangeTick == 0) {
                    if (pV->gear < pV->gearcount - 1) {
                        pV->engine.gearNewGear = pV->gear + 1;
                        pV->engine.gearChangeTick = 1;
                        gearStatus = gGearOut;
                        pV->gearout = gearStatus;
                    }
                } else if (pV->engine.gearNoChangeTick == 0) {
                    if (pV->gear >= 2) {
                        gd = pV->engine.fGearDown;
                        if (pV->enginerpm < gd || pV->engine.struggle) {
                            if (pV->acceleration < 0.0f && pV->gear > 2) {
                                pV->engine.gearNewGear = pV->gear - 2;
                            } else {
                                pV->engine.gearNewGear = pV->gear - 1;
                            }
                            pV->engine.gearChangeTick = 1;
                            gearStatus = gGearOut;
                            pV->gearout = gearStatus;
                        }
                    } else if (pV->engine.uMotion == 2 && pV->acceleration < 0.0f && pV->gear != -1) {
                        pV->engine.gearNewGear = -1;
                        pV->engine.gearChangeTick = 1;
                        gearStatus = gGearOut;
                        pV->gearout = gearStatus;
                    } else if (pV->engine.uMotion == 1 && pV->acceleration > 0.0f) {
                        pV->engine.gearNewGear = 1;
                        pV->engine.gearChangeTick = 1;
                        gearStatus = gGearOut;
                        pV->gearout = gearStatus;
                    }
                }
            }
        }

        // go on with the change
        if (pV->engine.gearChangeTick) {
            pV->engine.gearChangeTick++;
            pV->gearratioBeforeAdjustments = 0.0f;
            if (pV->engine.gearChangeTick >= gearChange) {
                pV->engine.lastGear = pV->gear;
                pV->gear = pV->engine.gearNewGear;
                if (pV->gear < pV->engine.lastGear) {
                    pV->engine.gearNoChangeTick = 1;
                } else {
                    pV->engine.gearNoChangeTick = 10;
                }
                pV->engine.gearChangeTick = 0;
                if (pV->gear == -1) {
                    pV->gearratioBeforeAdjustments = pV->gears[0];
                } else {
                    pV->gearratioBeforeAdjustments = pV->gears[pV->gear];
                }
                if (pV->engine.lastGear == 0) {
                    VehStartWheelsFromRPS(pV);
                }
                pV->gearFxCount = 85;
                if (pV->gear == 1) {
                    pV->uGearAccelScale = 45;
                }
            } else {
                pV->acceleration = 0.0f;
            }
        }
    }

    if (pV->gearout) {
        SoundGearOut(pV);
    }
    if (pV->gearFxCount) {
        pV->gearFxCount--;
    }
    if (pV->revFxCount) {
        pV->revFxCount--;
    }
    if (pV->uGearAccelScale) {
        pV->uGearAccelScale--;
    }

    pV->engine.fInputAccel = pV->acceleration;
    pV->gearratio = pV->gearratioBeforeAdjustments;
}

/*
================
VehVelPoint2

The velocity of a point of a body, which is given in the body's own directions
================
*/
sVec3 VehVelPoint2(sRigidBody *pB, sVec3 *pPos)
{
    sVec3 vV;
    sVec3 Velocity;
    sVec3 v;

    Qtn_RotVec(&vV, &pB->qOrientation, pPos);
    Velocity = pB->vVelocity;
    Vec3_Cross(&v, &pB->vWorldAngularVelocity, &vV);
    Vec3_AddEq(&Velocity, &v);

    return Velocity;
}

/*
================
CapMe

Limits a number to the range from -fCap to fCap
================
*/
f32 CapMe(f32 fTest, f32 fCap)
{
    if (fTest > fCap) {
        return fCap;
    }
    if (fTest < -fCap) {
        return -fCap;
    }
    return fTest;
}

/*
================
iCapMe

The same for a whole number
================
*/
s32 iCapMe(s32 sTest, s32 sCap)
{
    if (sTest > sCap) {
        return sCap;
    }
    if (sTest < -sCap) {
        return -sCap;
    }
    return sTest;
}

/*
================
fScaleMe

Converts a number from one scale to another. An old scale of 0 counts as 1
================
*/
f32 fScaleMe(f32 fTest, f32 oScale, f32 nScale)
{
    fTest *= nScale;
    if (oScale != 0.0f) {
        fTest /= oScale;
    }
    return fTest;
}

/*
================
iScaleMe

The same for a whole number
================
*/
s32 iScaleMe(s32 sTest, s32 oScale, s32 nScale)
{
    sTest *= nScale;
    if (oScale != 0) {
        sTest /= oScale;
    }
    return sTest;
}

/*
================
VehApplyForces

Does nothing any more: it only sets up the properties of a collision sound that is never played
================
*/
void VehApplyForces(sVehiclePhysics *pV, f32 timeSlice)
{
    sQtn qFriction;    // unused in the original as well
    sQtn qFrictionInverse;    // unused in the original as well
    sVec3 vVn;    // unused in the original as well
    sVec3 vVt;    // unused in the original as well
    sVec3 vRF;    // unused in the original as well
    sVec3 v;    // unused in the original as well
    sVec3 Velocity;    // unused in the original as well
    sVec3 vFriction;    // unused in the original as well
    sVec3 vVel1;    // unused in the original as well
    sVec3 vVel2;    // unused in the original as well
    sVec3 vForce1;    // unused in the original as well
    sVec3 vForce2;    // unused in the original as well
    sVec3 AngVelocity;    // unused in the original as well
    sSoundCollision collisionSoundProps;

    collisionSoundProps.speed = 0.0f;
    Vec3_Zero(&collisionSoundProps.pos);
}

f32 gTiltScale = 0.0001f;

/*
================
LevelBike

Turns a motorbike by pushing its front and its back in opposite directions: with both front masses in the air by what the rider does, otherwise by how
much the bike speeds up or brakes
================
*/
void LevelBike(sVehiclePhysics *pV)
{
    if (pV->nVehType == nVehBike) {
        sVec3 vCol;
        sVec3 vMom;       // unused in the original as well
        sVec3 vColPos;    // unused in the original as well

        Vec3_Zero(&vCol);
        if (!pV->wheel[0].ground && !pV->wheel[1].ground) {
            Vec3_Zero(&vCol);
            vCol.y = pV->sBikeTilt * 0.0001f;
            Qtn_RotVec(&vCol, &pV->Body.qOrientation, &vCol);
            Vec3_SubEq(&pV->wheel[0].pmBody.vVelocity, &vCol);
            Vec3_SubEq(&pV->wheel[1].pmBody.vVelocity, &vCol);
            Vec3_AddEq(&pV->wheel[2].pmBody.vVelocity, &vCol);
            Vec3_AddEq(&pV->wheel[3].pmBody.vVelocity, &vCol);

            Vec3_Zero(&vCol);
            vCol.x = pV->sBikeTurn * 0.0002f;
            Qtn_RotVec(&vCol, &pV->Body.qOrientation, &vCol);
            Vec3_AddEq(&pV->wheel[0].pmBody.vVelocity, &vCol);
            Vec3_AddEq(&pV->wheel[1].pmBody.vVelocity, &vCol);
            Vec3_SubEq(&pV->wheel[2].pmBody.vVelocity, &vCol);
            Vec3_SubEq(&pV->wheel[3].pmBody.vVelocity, &vCol);
        } else {
            Vec3_Zero(&vCol);
            vCol.y = pV->Body.vAccelerationBody.z;
            Vec3_Scale(&vCol, 0.002f);
            vCol.y = CapMe(vCol.y, 0.04f);
            Qtn_RotVec(&vCol, &pV->Body.qOrientation, &vCol);
            Vec3_AddEq(&pV->wheel[0].pmBody.vVelocity, &vCol);
            Vec3_AddEq(&pV->wheel[1].pmBody.vVelocity, &vCol);
            Vec3_SubEq(&pV->wheel[2].pmBody.vVelocity, &vCol);
            Vec3_SubEq(&pV->wheel[3].pmBody.vVelocity, &vCol);
        }
    }
}

/*
================
VehCreateForces

Works out each grounded wheel's driving or braking force from the engine, gear ratio, brakes and handbrake, and stores it in fCornerPower.
Slows or locks wheel spin directly when braking at low speed or under the handbrake
================
*/
void VehCreateForces(sVehiclePhysics *pV, f32 timeSlice)
{
    u32 i;
    f32 slip;
    sVec3 k[4];    // unused in the original as well
    sVec3 kAcc, kSpring, kVel;    // unused in the original as well
    sVec3 v, Velocity;    // unused in the original as well
    sVec3 vTractionCircle;    // unused in the original as well
    f32 fT;
    f32 fcc;
    f32 fForce;

    for (i = 0; i < pV->noOfWheels; i++) {
        fForce = 0.0f;
        fT = fabsf(pV->engine.fInputAccel) * pV->fEngineTorque * pV->rearaxleratio * pV->fGearRatioScale
                * pV->gearratio * pV->engine.fEfficiency;
        if (pV->fCornerTorque[i] != 0.0f && pV->gearratio != 0.0f) {
            fForce = fT * pV->fCornerTorque[i];
        }

        if (pV->engine.uGearing == 0) {
            if (pV->engine.uMotion == 1) {
                if (pV->Body.fSpeed > 8.0f) {
                    fForce = pV->engine.fInputAccel * pV->braking * pV->fCornerBrake[i];
                } else {
                    fForce = pV->engine.fInputAccel * pV->braking * pV->fCornerBrake[i] * 0.5f;
                }
            }
        } else {
            if (pV->acceleration < 0.0f) {
                if (pV->Body.fSpeed > 4.0f && pV->gearratio != 0.0f) {
                    if (pV->gear == -1) {
                        fForce = -pV->engine.fInputAccel * pV->braking * pV->fCornerBrake[i];
                    } else {
                        fForce = pV->engine.fInputAccel * pV->braking * pV->fCornerBrake[i];
                    }
                } else {
                    fForce = 0.0f;
                    slip = fabsf(pV->engine.fInputAccel) * pV->braking * pV->fCornerBrake[i];
                    slip = CapMe(slip, fabsf(pV->wheel[i].wheelRadVel));
                    if (pV->wheel[i].wheelRadVel > 0.0f) {
                        pV->wheel[i].wheelRadVel -= slip;
                    } else if (pV->wheel[i].wheelRadVel < 0.0f) {
                        pV->wheel[i].wheelRadVel += slip;
                    }
                }
            }
        }

        if (pV->handbrake) {
            if (pV->wheel[i].bFb) {
                if (pV->nVehType == nVehCar) {
                    pV->wheel[i].wheelRadVel = 0.0f;
                } else if (pV->nVehType == nVehTruck) {
                    pV->wheel[i].wheelRadVel *= fabsf((f32) pV->sBikeTurn) / 128.0f * 0.1f + 0.9f;
                }
            }
        }

        if (pV->wheel[i].ground) {
            fcc = pV->engine.fCC / pV->Body.fMass;
            if (fcc > 1.0f) {
                fcc = 1.0f;
            }
            pV->fCornerPower[i] = fForce * fcc;
            if (pV->gearratio == 0.0f) {
                pV->fCornerPower[i] = 0.0f;
            }
            if (pV->handbrake && pV->bAllStop) {
                pV->fCornerPower[i] = 0.0f;
            }
        }
    }
}

/*
================
VehUpdateSuspenion

Steps each wheel's visual body-roll spring from its weight share and builds the tilted body orientation matrix from the four springs.
Scales down pitch and roll angles below 20 m/s
================
*/
void VehUpdateSuspenion(sVehiclePhysics *pV, f32 timeSlice)
{
    u32 i;
    sVec3 k[4];    // unused in the original as well
    sVec3 kAcc, kSpring, kVel;    // unused in the original as well
    sVec3 v, Velocity;    // unused in the original as well
    sVec3 vTractionCircle;    // unused in the original as well

    for (i = 0; i < pV->noOfWheels; i++) {
        pV->wheel[i].sSus.fBodyAcc = -pV->wheel[i].sSus.fBodySpring * pV->bodyRollCK * pV->bodyRollCS;
        pV->wheel[i].sSus.fBodyAcc += (pV->wheel[i].weightPercent - 1.0f) * pV->bodyRollCS;
        pV->wheel[i].sSus.fBodyVel += pV->wheel[i].sSus.fBodyAcc * timeSlice;
        pV->wheel[i].sSus.fBodyVel -= timeSlice * pV->wheel[i].sSus.fBodyVel * pV->bodyRollCD;
        pV->wheel[i].sSus.fBodySpring += pV->wheel[i].sSus.fBodyVel * timeSlice;
    }

    {
        f32 fXAng;
        f32 fZAng;
        f32 z;

        fXAng = ((pV->wheel[0].sSus.fBodySpring + pV->wheel[1].sSus.fBodySpring)
                - (pV->wheel[2].sSus.fBodySpring + pV->wheel[3].sSus.fBodySpring)) * 0.5f;
        fZAng = ((pV->wheel[0].sSus.fBodySpring + pV->wheel[2].sSus.fBodySpring)
                - (pV->wheel[1].sSus.fBodySpring + pV->wheel[3].sSus.fBodySpring)) * 0.5f;

        fXAng = sinf(fXAng) * pV->bodyRollTiltScale;
        fZAng = sinf(fZAng) * pV->bodyRollRollScale;

        fXAng = CapMe(fXAng, PI / 16.0f);
        fZAng = CapMe(fZAng, PI / 8.0f);

        z = fabsf(pV->Body.vVelocityBody.z);
        if (z < 20.0f) {
            fXAng *= z / 20.0f;
            fZAng *= z / 20.0f;
        }

        pV->fBodyRollXAng = fXAng;
        pV->fBodyRollZAng = fZAng;

        Mat33_SetIdentity(&pV->Body.mOrientationAdd);
        Mat33_SetRotXYZFloat(&pV->Body.mOrientationAdd, fXAng, 0.0f, fZAng);
        Mat33_Mul(&pV->Body.mOrientationBody, &pV->Body.mOrientationAdd, &pV->Body.mOrientation);
    }
}

/*
================
VehWeight3d

A weight in the body's own directions
================
*/
sVec3 VehWeight3d(sVehiclePhysics *pV, f32 w)
{
    sVec3 sW;

    sW.x = 0.0f;
    sW.y = w;
    sW.z = 0.0f;
    Vec3_MulMat(&sW, &sW, &pV->Body.mOrientation);

    return sW;
}

f32 gHackWTScaleFB = 0.1f;
f32 gHackWTScaleLR = 0.1f;

/*
================
VehWeightTransfer

Shares the weight of a vehicle among its wheels: speeding up shifts it to one end, turning to one side. Also sets how far each wheel steers, the inner
ones further than the outer ones, and which wheels brake
================
*/
void VehWeightTransfer(sVehiclePhysics *pV)
{
    f32 weight, wfront;
    f32 wshiftedz, wshiftedx;
    f32 acksteer;
    f32 wm;
    f32 w[4], s[4];
    u32 i, j;

    weight = pV->Body.fMass * 9.80665f;
    wfront = weight * (pV->axlelength * 0.5f) / pV->axlelength;

    // at rest every wheel bears the same
    s[0] = wfront * (pV->axlewidth * 0.5f) / pV->axlewidth;
    s[1] = wfront * (pV->axlewidth * 0.5f) / pV->axlewidth;
    s[2] = wfront * (pV->axlewidth * 0.5f) / pV->axlewidth;
    s[3] = wfront * (pV->axlewidth * 0.5f) / pV->axlewidth;

    wshiftedz = pV->Body.vAccelerationBody.z / 9.80665f * -fabsf(pV->vWheelPos[0].y) / pV->axlelength;
    wshiftedz *= gHackWTScaleFB;
    wm = (s[0] + s[2]) * wshiftedz;
    w[0] = s[0] + wm;
    w[2] = s[2] - wm;
    wm = (s[1] + s[3]) * wshiftedz;
    w[1] = s[1] + wm;
    w[3] = s[3] - wm;

    wshiftedx = (pV->yawspeed + pV->yawspeed) / 9.80665f * -fabsf(pV->vWheelPos[0].y) / pV->axlewidth;
    wshiftedx *= gHackWTScaleLR;
    wm = (w[0] + w[1]) * wshiftedx;
    w[0] += wm;
    w[1] -= wm;
    wm = (w[2] + w[3]) * wshiftedx;
    w[2] += wm;
    w[3] -= wm;

    if (pV->noOfWheels == 4) {
        pV->cornerWeight[0] = VehWeight3d(pV, w[0]);
        pV->cornerWeight[1] = VehWeight3d(pV, w[1]);
        pV->cornerWeight[2] = VehWeight3d(pV, w[2]);
        pV->cornerWeight[3] = VehWeight3d(pV, w[3]);
    } else if (pV->noOfWheels == 2) {
        w[0] = w[0] + w[1];
        w[2] = w[2] + w[3];
        pV->cornerWeight[0] = VehWeight3d(pV, w[0]);
        pV->cornerWeight[1] = VehWeight3d(pV, w[2]);
    } else {
        dprintf("WEIGHT TODO");
    }

    for (i = 0; i < pV->noOfWheels; i++) {
        pV->wheel[i].weight = Vec3_Len(&pV->cornerWeight[i]);
        pV->wheel[i].weightPercent = pV->wheel[i].weight / s[i];
    }

    // the wheels of one axle don't stand quite parallel in a turn
    if (pV->noOfWheels == 2) {
        acksteer = 0.0f;
    } else {
        if (pV->steerangle < 0.0f) {
            acksteer = pV->steerangle * gAckDegree;
        } else {
            acksteer = -pV->steerangle * gAckDegree;
        }
    }

    switch (pV->nSteer) {
    case nFrontSteer:
        for (i = 0; i < pV->noOfWheels; i++) {
            if (!pV->wheel[i].bFb) {
                pV->fCornerPowerDirection[i] = pV->steerangle;
                pV->fCornerPowerDirection4Visuals[i] = pV->fVisualSteerAngle;
                pV->wheel[i].bSteerable = true;
                if (pV->wheel[i].bLr) {
                    pV->fCornerPowerDirection[i] -= acksteer;
                    pV->fCornerPowerDirection4Visuals[i] -= acksteer;
                } else {
                    pV->fCornerPowerDirection[i] += acksteer;
                    pV->fCornerPowerDirection4Visuals[i] += acksteer;
                }
            } else {
                pV->fCornerPowerDirection[i] = 0.0f;
                pV->fCornerPowerDirection4Visuals[i] = 0.0f;
                pV->wheel[i].bSteerable = false;
            }
        }
        break;

    case nRearSteer:
        for (i = 0; i < pV->noOfWheels; i++) {
            if (pV->wheel[i].bFb) {
                pV->fCornerPowerDirection[i] = pV->steerangle;
                pV->fCornerPowerDirection4Visuals[i] = pV->fVisualSteerAngle;
                pV->wheel[i].bSteerable = true;
                if (pV->wheel[i].bLr) {
                    pV->fCornerPowerDirection[i] += acksteer;
                    pV->fCornerPowerDirection4Visuals[i] += acksteer;
                } else {
                    pV->fCornerPowerDirection[i] -= acksteer;
                    pV->fCornerPowerDirection4Visuals[i] -= acksteer;
                }
            } else {
                pV->fCornerPowerDirection[i] = 0.0f;
                pV->fCornerPowerDirection4Visuals[i] = 0.0f;
                pV->wheel[i].bSteerable = false;
            }
        }
        break;

    case nAllSteer:
        for (i = 0; i < pV->noOfWheels; i++) {
            if (!pV->wheel[i].bFb) {
                pV->fCornerPowerDirection[i] = pV->steerangle;
                pV->fCornerPowerDirection4Visuals[i] = pV->fVisualSteerAngle;
                pV->wheel[i].bSteerable = true;
                if (pV->wheel[i].bLr) {
                    pV->fCornerPowerDirection[i] -= acksteer;
                    pV->fCornerPowerDirection4Visuals[i] -= acksteer;
                } else {
                    pV->fCornerPowerDirection[i] += acksteer;
                    pV->fCornerPowerDirection4Visuals[i] += acksteer;
                }
            } else {
                pV->fCornerPowerDirection[i] = -pV->steerangle;
                pV->fCornerPowerDirection4Visuals[i] = -pV->fVisualSteerAngle;
                pV->wheel[i].bSteerable = true;
                if (pV->wheel[i].bLr) {
                    pV->fCornerPowerDirection[i] += acksteer;
                    pV->fCornerPowerDirection4Visuals[i] += acksteer;
                } else {
                    pV->fCornerPowerDirection[i] -= acksteer;
                    pV->fCornerPowerDirection4Visuals[i] -= acksteer;
                }
            }
        }
        break;

    case nBikeSteer:
        for (i = 0; i < pV->noOfWheels; i++) {
            if (i == 0) {
                pV->fCornerPowerDirection[i] = pV->steerangle;
                pV->fCornerPowerDirection4Visuals[i] = pV->fVisualSteerAngle;
                pV->wheel[i].bSteerable = true;
            } else {
                pV->fCornerPowerDirection[i] = 0.0f;
                pV->fCornerPowerDirection4Visuals[i] = 0.0f;
                pV->wheel[i].bSteerable = false;
            }
        }
        break;
    }

    // the braking wheels share the force
    j = 0;
    switch (pV->nBrake) {
    case nFrontBrake:
        for (i = 0; i < pV->noOfWheels; i++) {
            if (!pV->wheel[i].bFb) {
                j++;
            }
        }
        for (i = 0; i < pV->noOfWheels; i++) {
            if (j && !pV->wheel[i].bFb) {
                pV->fCornerBrake[i] = 1.0f / j;
            } else {
                pV->fCornerBrake[i] = 0.0f;
            }
        }
        break;

    case nRearBrake:
        for (i = 0; i < pV->noOfWheels; i++) {
            if (pV->wheel[i].bFb) {
                j++;
            }
        }
        for (i = 0; i < pV->noOfWheels; i++) {
            if (j && pV->wheel[i].bFb) {
                pV->fCornerBrake[i] = 1.0f / j;
            } else {
                pV->fCornerBrake[i] = 0.0f;
            }
        }
        break;

    case nAllBrake:
        for (i = 0; i < pV->noOfWheels; i++) {
            pV->fCornerBrake[i] = 1.0f / pV->noOfWheels;
        }
        break;
    }
}

/*
================
VehXWheelDrive

Shares the engine's torque evenly among the wheels that it drives: all, those in front or those at the back. The other wheels get none
================
*/
void VehXWheelDrive(sVehiclePhysics *pV)
{
    u32 i, j;

    if (!pV->noOfWheels) {
        // nothing under this test in the release
    }

    switch (pV->nWheelDrive) {
    case n4WD:
        for (i = 0; i < pV->noOfWheels; i++) {
            pV->fCornerTorque[i] = 1.0f / pV->noOfWheels;
        }
        break;

    case n4WDactive:
        for (i = 0; i < pV->noOfWheels; i++) {
            pV->fCornerTorque[i] = 1.0f / pV->noOfWheels;
        }
        break;

    case nFWD:
        // BUG: bFb is set for the wheels at the back, so front-wheel drive turns these, and rear-wheel drive below those in front
        for (i = 0, j = 0; i < pV->noOfWheels; i++) {
            if (pV->wheel[i].bFb) {
                j++;
            }
        }
        for (i = 0; i < pV->noOfWheels; i++) {
            if (j && pV->wheel[i].bFb) {
                pV->fCornerTorque[i] = 1.0f / j;
            } else {
                pV->fCornerTorque[i] = 0.0f;
            }
        }
        break;

    case nRWD:
        for (i = 0, j = 0; i < pV->noOfWheels; i++) {
            if (!pV->wheel[i].bFb) {
                j++;
            }
        }
        for (i = 0; i < pV->noOfWheels; i++) {
            if (j && !pV->wheel[i].bFb) {
                pV->fCornerTorque[i] = 1.0f / j;
            } else {
                pV->fCornerTorque[i] = 0.0f;
            }
        }
        break;

    default:
        for (i = 0; i < pV->noOfWheels; i++) {
            pV->fCornerTorque[i] = 1.0f / pV->noOfWheels;
        }
        break;
    }
}

/*
================
VehCalculateSlips

How fast the ends of the vehicle move sideways because it turns
================
*/
void VehCalculateSlips(sVehiclePhysics *pV)
{
    if (pV->Body.vVelocityBody.z >= 0.0f) {
        pV->yawspeed = pV->axlelength * 0.5f * pV->Body.vAngularVelocity.y;
    } else {
        pV->yawspeed = pV->axlelength * 0.5f * -pV->Body.vAngularVelocity.y;
    }
}

/*
================
RigidBodyReset

Clears a rigid body's motion, position and forces, sets its mass and inverse mass from weight, and resets its orientation to zero angles.
The box dimensions are unused
================
*/
void RigidBodyReset(sRigidBody *pB, f32 weight, f32 width, f32 height, f32 length)
{
    Vec3_Zero(&pB->vVelocity);
    Vec3_Zero(&pB->vAngularVelocity);
    Vec3_Zero(&pB->vPosition);
    Vec3_Zero(&pB->vForces);
    Vec3_Zero(&pB->vMoments);
    Vec3_Zero(&pB->vCollisionBodyForce);

    pB->fMass = weight;
    pB->fMassInverse = 1.0f / weight;

    Qtn_FromEuler(&pB->qOrientation, 0.0f, 0.0f, 0.0f);
    Qtn_ToMat(&pB->mOrientation, &pB->qOrientation);
}

/*
================
PointMassReset

Clears a point mass and sets its position, mass, size, air resistance, identity orientation and upward ground normal
================
*/
void PointMassReset(sPointMass *pPM, f32 x, f32 y, f32 z, f32 mass, f32 dim, f32 airRes)
{
    memset(pPM, 0, sizeof(sPointMass));
    pPM->fMass = mass;
    Qtn_SetIdentity(&pPM->qOrientation);
    pPM->vPosition.x = x;
    pPM->vPosition.y = y;
    pPM->vPosition.z = z;
    pPM->fDimension = dim;
    pPM->fAirResistance = airRes;
    Qtn_ToMat(&pPM->mOrientation, &pPM->qOrientation);
    Vec3_Zero(&pPM->vNorm);
    pPM->vNorm.y = 1.0f;
    pPM->vVelocity.y = 0.0f;
    pPM->vVelocity.x = 0.0f;
    pPM->vVelocity.z = 0.0f;
}

/*
================
SpringReset

Sets a spring between two point masses. x, y and z say along which of the body's directions it works
================
*/
void SpringReset(sSpring *pSP, sPointMass *p1, sPointMass *p2, f32 ks, f32 kd, f32 length, bool x, bool y, bool z)
{
    memset(pSP, 0, sizeof(sSpring));
    pSP->fKs = ks;
    pSP->fKd = kd;
    pSP->pP1 = p1;
    pSP->pP2 = p2;
    pSP->fRestLen = length;
    pSP->uxC = x;
    pSP->uyC = y;
    pSP->uzC = z;
}

/*
================
SpringResetBody

Sets one structural body spring between two corner point masses, using indices 0 to 3 for body corners and 4 to 7 for wheel corners.
Its rest length is computed from the skeleton corner offsets, with a 0.6 m vertical offset when connecting a body corner to a wheel corner
================
*/
void SpringResetBody(sVehiclePhysics *pV, u32 spring, u32 body1, u32 body2)
{
    sVec3 v;
    sSpring *pSP;
    f32 len;    // our name

    Vec3_Sub(&v, &pV->vBodyPosFromSkel4PMs[body1 & 3], &pV->vBodyPosFromSkel4PMs[body2 & 3]);
    if (body1 >= 4 && body2 < 4) {
        v.y += 0.6f;
    }
    if (body2 >= 4 && body1 < 4) {
        v.y += 0.6f;
    }
    len = Vec3_Len(&v);

    pSP = &pV->sBodySprings[spring];
    memset(pSP, 0, sizeof(sSpring));
    pSP->fKs = 70000.0f;
    pSP->fKd = 7000.0f;

    if (body1 < 4) {
        pSP->pP1 = &pV->wheel[body1].pmBody;
    } else {
        pSP->pP1 = &pV->wheel[body1 - 4].pmWheel;
    }

    if (body2 < 4) {
        pSP->pP2 = &pV->wheel[body2].pmBody;
    } else {
        pSP->pP2 = &pV->wheel[body2 - 4].pmWheel;
    }

    pSP->uI1 = body1 & 3;
    pSP->uI2 = body2 & 3;
    pSP->fRestLen = len;
    pSP->uxC = true;
    pSP->uyC = false;
    pSP->uzC = true;
}

/*
================
SpringResets

Sets the springs that hold the four corners of the body together: along the sides, across the ends, and the diagonals
================
*/
void SpringResets(sVehiclePhysics *pV)
{
    SpringResetBody(pV, 0, 0, 1);
    SpringResetBody(pV, 1, 2, 3);
    SpringResetBody(pV, 2, 0, 2);
    SpringResetBody(pV, 3, 1, 3);
    SpringResetBody(pV, 4, 0, 3);
    SpringResetBody(pV, 5, 1, 2);
}

/*
================
SpringSuspensionResets

Sets the four vertical suspension springs starting at slot j in sBodySprings, connecting each wheel's body and wheel point masses
================
*/
void SpringSuspensionResets(sVehiclePhysics *pV, u32 j, f32 ks, f32 kd)
{
    u32 i;

    for (i = 0; i < 4; i++) {
        // the same at the back and in front
        if (i & 2) {
            SpringReset(&pV->sBodySprings[j + i], &pV->wheel[i].pmBody, &pV->wheel[i].pmWheel, ks, kd, pV->fSusLength, false, true, false);
        } else {
            SpringReset(&pV->sBodySprings[j + i], &pV->wheel[i].pmBody, &pV->wheel[i].pmWheel, ks, kd, pV->fSusLength, false, true, false);
        }
    }
}

/*
================
CarPhysicsReset

Clears a vehicle's physics and puts it at its start, with the values for its kind: a car or a truck has four wheels, a motorbike two
================
*/
void CarPhysicsReset(sVehiclePhysics *pV, sVec3 *pPos, sMat33 *pMat, u32 type, u32 uVehModelId)
{
    sRigidBody *pB;    // our name
    f32 dir;           // our name
    u32 i;

    timePassed = 0.0f;

    memset(pV, 0, sizeof(sVehiclePhysics));

    pV->uModel = uVehModelId;

    dir = atan2f(pMat->Zx, pMat->Zz);
    pV->vStartPos.x = pPos->x;
    pV->vStartPos.y = pPos->y + 0.25f;
    pV->vStartPos.z = pPos->z;
    pV->fStartDir = dir;

    pV->fBodyMass = 250.0f;
    pV->fWheelMass = 25.0f;
    pV->fSusLength = 0.8f;
    SpringSuspensionResets(pV, 6, 32000.0f, 1500.0f);

    if (type == nVehCar || type == nVehTruck) {
        if (type == nVehTruck) {
            pV->nVehType = nVehTruck;
        } else {
            pV->nVehType = nVehCar;
        }
        pV->noOfWheels = 4;
        RigidBodyReset(&pV->Body, 2510.0f, 1.7f, 1.8f, 4.0f);
        pV->uSpringCount = 10;
        pV->nWheelDrive = n4WD;
        pV->nSteer = nFrontSteer;
        pV->nBrake = nRearBrake;
        pV->rearaxleratio = 3.07f;
        pV->axlelength = 2.61f;
        pV->axlewidth = 1.68f;
        pV->vCG.x = 0.0f;
        pV->vCG.y = 0.0f;
        pV->vCG.z = 0.0f;
        for (i = 0; i < pV->noOfWheels; i++) {
            pV->wheel[i].width = 0.15f;
        }
        pV->vCofG.x = 0.0f;
        pV->vCofG.y = -0.8f;
        pV->vCofG.z = 0.0f;
        pV->vCofR.x = 0.0f;
        pV->vCofR.y = 0.0f;
        pV->vCofR.z = 0.0f;
    } else if (type == nVehBike) {
        pV->nVehType = nVehBike;
        pV->noOfWheels = 2;
        RigidBodyReset(&pV->Body, 2510.0f, 1.7f, 1.8f, 2.8f);
        pV->uSpringCount = 10;
        pV->nWheelDrive = n4WD;
        pV->nSteer = nBikeSteer;
        pV->nBrake = nRearBrake;
        pV->rearaxleratio = 3.07f;
        pV->fBikeSusScale[0] = 1.3f;
        pV->fBikeSusScale[1] = 2.3f;
        pV->axlelength = 2.61f;
        pV->axlewidth = 1.68f;
        pV->vCG.x = 0.0f;
        pV->vCG.y = 0.44f;
        pV->vCG.z = 0.0f;
        for (i = 0; i < pV->noOfWheels; i++) {
            pV->wheel[i].width = 0.15f;
        }
    }

    VehCreateData(pV);

    pV->Body.vPosition.x = pPos->x;
    pV->Body.vPosition.y = pPos->y;
    pV->Body.vPosition.z = pPos->z;
    pV->Body.mOrientation = *pMat;
    Qtn_FromMat(&pV->Body.qOrientation, pMat);
    pV->Body.vVelocity.x = 4.0f;
    pV->Body.vVelocity.z = 0.0f;
    pV->Body.vVelocity.y = 0.0f;

    Qtn_ToMat(&pV->Body.mOrientation, &pV->Body.qOrientation);
    pV->Body.qOrientationInverse = pV->Body.qOrientation;
    Qtn_Inv(&pV->Body.qOrientationInverse);
    Qtn_ToMat(&pV->Body.mOrientationInverse, &pV->Body.qOrientationInverse);
    Qtn_ToMat(&pV->Body.mOrientation, &pV->Body.qOrientation);
    Vec3_MulMat(&pV->Body.vVelocityBody, &pV->Body.vVelocity, &pV->Body.mOrientationInverse);
    Vec3_MulMat(&pV->Body.vAccelerationBody, &pV->Body.vAcceleration, &pV->Body.mOrientationInverse);

    pB = &pV->Body;
    pB->fDirection = Vec3_DirectionY(&pV->Body.vVelocity);
    pB->fRelativeFacing = Vec3_DirectionY(&pV->Body.vVelocityBody);
    pB->fFacing = pB->fDirection - pB->fRelativeFacing;

    pV->engine.fCC = 2389.0f;
    pV->engine.fFriction = 47.78f;
    pV->gear = -2;
    pV->engine.uGearing = 0;
    pV->engine.uAnalog = 0;

    pV->fBodyRollXAng = 0.0f;
    pV->fBodyRollZAng = 0.0f;

    if (pV->nVehType == nVehBike) {
        pV->filterV.primary = 0.0032f;
        pV->filterV.secondary = 0.0032f;
        pV->filterV.central = 2.0f;
    } else {
        pV->filterV.primary = 0.0128f;
        pV->filterV.secondary = 0.0064f;
        pV->filterV.central = 3.0f;
    }
}

/*
================
CarPhysicsConfigure

Works out what depends on a vehicle's own values once they are set: its mass and size, the data of its wheels, its matrices and the spheres of its
body. Keeps where it is
================
*/
void CarPhysicsConfigure(sVehiclePhysics *pV)
{
    sVec3 topMin, topMax;
    sVec3 botMin, botMax;
    sVec3 pos;
    sQtn dir;
    sRigidBody *pB;

    pB = &pV->Body;
    pos = pB->vPosition;
    dir = pB->qOrientation;

    pV->vCG = pV->vCofG;
    Vec3_Sub(&pV->vCR, &pV->vCofR, &pV->vCofG);

    RigidBodyReset(pB, pB->fMass, pB->vDimension.x, pB->vDimension.y, pB->vDimension.z);
    VehCreateData(pV);
    pB->vPosition = pos;
    pB->qOrientation = dir;
    pB->qOrientationInverse = pB->qOrientation;
    Qtn_Inv(&pB->qOrientationInverse);
    Qtn_ToMat(&pB->mOrientationInverse, &pB->qOrientationInverse);
    Qtn_ToMat(&pB->mOrientation, &pB->qOrientation);
    Vec3_MulMat(&pB->vVelocityBody, &pB->vVelocity, &pB->mOrientationInverse);
    Vec3_MulMat(&pB->vAccelerationBody, &pB->vAcceleration, &pB->mOrientationInverse);

    pB->fDirection = Vec3_DirectionY(&pB->vVelocity);
    pB->fRelativeFacing = Vec3_DirectionY(&pB->vVelocityBody);
    pB->fFacing = pB->fDirection - pB->fRelativeFacing;

    pV->fBodyCollisionForceMagnitude = 0.0f;
    Vec3_Zero(&pV->vBodyCollisionForce);
    Vec3_Zero(&pV->vBodyCollisionPosition);

    Vec3_Sub(&topMin, &pV->vBoxV[0], &pV->vBoxH[0]);
    Vec3_Add(&topMax, &pV->vBoxV[0], &pV->vBoxH[0]);
    Vec3_Sub(&botMin, &pV->vBoxV[1], &pV->vBoxH[1]);
    Vec3_Add(&botMax, &pV->vBoxV[1], &pV->vBoxH[1]);
    pV->numBodySpheres = CarPhysicsInitBodySpheres(pV, pV->bodySphereList, 26, &topMin, &topMax, &botMin, &botMax);
}

/*
================
SDunnKeystrokes

A programmer's keys for debugging: b and h set the gravity in flight, d and f switch the step mode off and on
================
*/
bool SDunnKeystrokes(u8 key, u8 flags)
{
    switch (key) {
    default:
        return false;
    case 'b':
        gFlightGravity = 9.80665f * 1.75f;
        break;
    case 'd':
        gDebugStepping = false;
        break;
    case 'f':
        gDebugStepping = true;
        break;
    case 'h':
        gFlightGravity = 0.0f;
        break;
    }
    return false;
}

static f32 hackyCheat = 0.0f;
bool gNoCol4Rob = false;
bool gNoCatch4Rob = false;
bool gNoSusp4Rob = false;

/*
================
CarPhysicsCollisionTick

Collides the body of a vehicle with the world, and notes the damage and the sound of it
================
*/
void CarPhysicsCollisionTick(sVehiclePhysics *pV, f32 timeSlice)
{
    CarPhysicsBodyCollision(pV, timeSlice, true);
    DamageRecord(&pV->vBodyCollisionPosition, &pV->vBodyCollisionForce, &pV->damage);

    {
        sSoundCollision col;

        col.pos = pV->vBodyCollisionPosition;
        col.speed = Vec3_Len(&pV->vBodyCollisionForce);
        col.pVehPhys = pV;
        SoundCollision(&col);
    }
}

/*
================
PhysicsTick

Moves a vehicle by one time step: what its wheels touch, the grip and the damage, the point masses and the springs between them, the body that they
make up, and last the gearbox, the engine and the forces for the next step. Then plays the effects of the player's pad
================
*/
void PhysicsTick(sVehiclePhysics *pV, f32 timeSlice)
{
    u32 i, j;
    sRigidBody *pB;
    f32 f, f2;
    sVec3 v, v2;
    sVec3 v3, vF, vLR, vC;    // unused in the original as well
    sMat33 m, m2;             // unused in the original as well
    bool bOldGround;
    u32 uTouch;
    s32 k;

    pB = &pV->Body;

    // without a rider a motorbike isn't driven
    if (pV->nVehType == nVehBike && pV->bOffBike) {
        pV->acceleration = 0.0f;
        pV->steerangle = 0.0f;
        pV->handbrake = 0;
        pV->uOffBikeCount++;
    } else {
        pV->uOffBikeCount = 0;
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            if (pV->wheel[i].damCount[j]) {
                pV->wheel[i].damCount[j]--;
            }
        }
        DamageToSuspension(pV, i, 0.0f);
        DamageToTyres(pV, i, 0.0f);
        DamageToSteering(pV, i, 0.0f);
    }
    DamageToEngine(pV, 0.0f);
    if (pV->damCount) {
        pV->damCount--;
    }

    // the top speeds waver a little
    pV->fTopReverseSpeedUsed = pV->fTopReverseSpeed + RandomGetRange2(0, 10);
    pV->fTopSpeedUsed = gVehicleTopSpeed[pV->uModel] + RandomGetRange2(0, 10);

    pV->uLastWheelsOnGround = pV->uWheelsOnGround;
    pV->uWheelsOnGround = 0;
    pV->uGroundHitCount = 0;

    // what the wheels touch pushes them up, and the body sideways
    for (i = 0; i < 4; i++) {
        sVec3 vcopy;

        if (gNoCol4Rob) {
            pV->wheel[i].pmWheel.bContact = false;
            pV->wheel[i].ground = false;
        } else if (pV->bOffBike) {
            pV->wheel[i].pmWheel.bContact = false;
            pV->wheel[i].ground = false;
        } else {
            bOldGround = pV->wheel[i].ground;
            // nothing reads the copy
            vcopy = v = PointMassWorldCollide(&pV->wheel[i].pmWheel, timeSlice, &pV->sDCC, i, pV);
            pV->wheel[i].MaterialType = pV->wheel[i].pmWheel.sMatD.CMat;
            pV->wheel[i].ground = pV->wheel[i].pmWheel.bContact;
            pV->wheel[i].pmBody.sMatD = pV->wheel[i].pmWheel.sMatD;
            if (pV->wheel[i].ground) {
                pV->uWheelsOnGround++;
                pV->wheel[i].uOffGroundCount = 0;
                if (!bOldGround) {
                    pV->wheel[i].groundHit = true;
                    pV->uGroundHitCount++;
                } else {
                    pV->wheel[i].groundHit = false;
                }
            } else {
                pV->wheel[i].uOffGroundCount++;
                pV->wheel[i].groundHit = false;
            }

            Vec3_Neg(&v);
            v2 = v;
            Vec3_Scale(&v, pV->wheel[i].pmWheel.fMass / timeSlice);
            f = Vec3_Dot(&v, (sVec3 *) &pV->Body.mOrientation.Yx);
            Vec3_ScaleCopy(&v, (sVec3 *) &pV->Body.mOrientation.Yx, f);
            Vec3_AddEq(&pV->wheel[i].pmWheel.vForces, &v);
            pV->wheel[i].pmWheel.vColChange = v;

            Vec3_Scale(&v2, pV->wheel[i].pmBody.fMass / timeSlice);
            f = Vec3_Dot(&v2, (sVec3 *) &pV->Body.mOrientation.Yx);
            Vec3_ScaleAdd(&v2, (sVec3 *) &pV->Body.mOrientation.Yx, -f);
            Vec3_Scale(&v2, 1.0f - fabsf(pV->wheel[i].pmWheel.vNorm.y));
            Vec3_AddEq(&pV->wheel[i].pmBody.vForces, &v2);
            pV->wheel[i].pmBody.vColChange = v2;
        }
    }

    // in water only with all four
    for (i = 0, j = 0; i < 4; i++) {
        if (pV->wheel[i].pmWheel.sMatD.CMat == COLMAT_CONCRETE_SUBMERGED) {
            j++;
        }
    }
    for (i = 0; i < 4; i++) {
        if (j == 4) {
            pV->wheel[i].pmBody.bInWater = true;
            pV->wheel[i].pmWheel.bInWater = true;
        } else {
            pV->wheel[i].pmBody.bInWater = false;
            pV->wheel[i].pmWheel.bInWater = false;
        }
    }

    // where the suspension is at its end the body can't come any closer to the wheel
    for (i = 0; i < 4; i++) {
        if (pV->wheel[i].pmWheel.bGrounded) {
            Vec3_Sub(&v, &pV->wheel[i].pmBody.vVelocity, &pV->wheel[i].pmWheel.vVelocity);
            f = Vec3_Dot(&v, (sVec3 *) &pV->Body.mOrientation.Yx);
            if (f < 0.0f) {
                Vec3_ScaleAdd(&pV->wheel[i].pmBody.vVelocity, (sVec3 *) &pV->Body.mOrientation.Yx, -f);
            }
        }
    }

    // a motorbike has two point masses for each wheel
    for (i = 0; i < 4; i++) {
        if (pV->nVehType == nVehBike) {
            j = i / 2;
        } else {
            j = i;
        }
        pV->fCornerPowerDirection4PMs[i] = pV->fCornerPowerDirection[j];
        pV->fCornerTorque4PMs[i] = pV->fCornerTorque[j];
        pV->fCornerPower4PMs[i] = pV->fCornerPower[j];
        pV->wheel[i].pmBody.fAirResistance = pV->Body.fAirResistance / 4.0f;
        pV->wheel[i].pmWheel.fAirResistance = pV->Body.fAirResistance / 4.0f;
    }

    for (i = 0; i < 4; i++) {
        VehTribology(pV, i, timeSlice);
    }
    VehCalcDamage(pV);
    LevelBike(pV);

    if (pV->uWheelsOnGround) {
        pV->fGroundSpeed = pV->Body.fSpeed;
        if (pV->fGroundSpeed < 10.0f) {
            pV->fGroundSpeed = 10.0f;
        }
    }

    f = 0.0f;
    for (i = 0; i < 4; i++) {
        PointMassUpdate(pV, &pV->wheel[i].pmBody, timeSlice, i, pV->acceleration);
        if (!gNoSusp4Rob) {
            PointMassUpdate(pV, &pV->wheel[i].pmWheel, timeSlice, i + 4, pV->acceleration);
            if (pV->nVehType == nVehBike) {
                f2 = 1600.0f;
            } else {
                f2 = 1300.0f;
            }
            if (pV->wheel[i].pmWheel.vAcceleration.y > f2) {
                DamageToSuspension(pV, i, 0.25f);
            }
            Vec3_Sub(&v, &pV->wheel[i].pmBody.vPosition, &pV->wheel[i].pmBody.vOldPosition);
            f += Vec3_Len(&v);
        }
    }
    pV->fMoveDist = f;

    memset(gDbgFTForces, 0, sizeof(gDbgFTForces));

    f = 0.0f;
    for (i = 0; i < pV->uSpringCount; i++) {
        SpringUpdate(&pV->sBodySprings[i], &pV->Body, i, pV);
        if (i >= 6) {
            f += fabsf(pV->sBodySprings[i].fDeltaP - pV->sBodySprings[i].fOldDeltaP);
        }
    }
    pV->fSpringMoveDist = f;

    // when nearly nothing moves any more, it is held where it is
    if (pV->fMoveDist < 0.03f && pV->fSpringMoveDist < 0.01f && pV->uWheelsOnGround) {
        if (pV->acceleration == 0.0f || pV->gearratio == 0.0f) {
            for (i = 0; i < 4; i++) {
                pV->wheel[i].pmBody.vPosition = pV->wheel[i].pmBody.vOldPosition;
                pV->wheel[i].pmWheel.vPosition = pV->wheel[i].pmWheel.vOldPosition;
                pV->wheel[i].wheelRad = pV->wheel[i].oldWheelRad;
                if (pV->gearratio != 0.0f) {
                    pV->engine.fRPS = 0.0f;
                }
            }
        }
        pV->bAllStop = true;
        pV->allStopTime++;
    } else {
        pV->bAllStop = false;
        pV->allStopTime = 0;
    }

    // where the wheels point. Damage to the steering turns them apart
    for (i = 0; i < 4; i++) {
        if (pV->wheel[i].pmWheel.bContact) {
            pV->wheel[i].pmBody.fDir = pV->fCornerPowerDirection4PMs[i] * (pV->steering / 1500.0f) * pV->fSteeringSensitivity;
            if (pV->wheel[i].bLr) {
                pV->wheel[i].pmBody.fDir += pV->wheel[i].damSteering * 0.2f;
            } else {
                pV->wheel[i].pmBody.fDir -= pV->wheel[i].damSteering * 0.2f;
            }
        } else {
            Vec3_Zero(&pV->wheel[i].pmBody.vDriveForceChange);
        }
    }

    // the suspension ends 0.25 above the wheel
    for (i = 0; i < 4; i++) {
        v = pV->wheel[i].pmBody.vForces;    // nothing reads it
        Vec3_Sub(&v, &pV->wheel[i].pmBody.vPosition, &pV->wheel[i].pmWheel.vPosition);
        f = Vec3_Dot(&v, (sVec3 *) &pV->Body.mOrientation.Yx);
        pV->wheel[i].sSus.fSusYLen = f;
        if (f < 0.25f) {
            pV->wheel[i].pmWheel.bGrounded = true;
            pV->wheel[i].pmBody.vVelocity = pV->wheel[i].pmWheel.vVelocity;
            f = 0.25f - f;
            Vec3_ScaleAdd(&pV->wheel[i].pmBody.vPosition, (sVec3 *) &pV->Body.mOrientation.Yx, f);
        } else {
            pV->wheel[i].pmWheel.bGrounded = false;
        }
    }

    RigidBodyFillDataFromPointMasses(pV, timeSlice);
    VehUpdateSuspenion(pV, timeSlice);

    for (i = 0; i < 4; i++) {
        Vec3_Sub(&v, &pV->wheel[i].pmBody.vPosition, &pV->wheel[i].pmWheel.vPosition);
        f = Vec3_Dot(&v, (sVec3 *) &pV->Body.mOrientation.Yx);
        pV->wheel[i].sSus.fSusYLen = f;
    }
    PointMassCatchUpWheels(pV, timeSlice);

    if (pV->noOfWheels == 4) {
        pV->axlelength = fabsf(pV->wheel[0].vCR2W.z - pV->wheel[2].vCR2W.z);
        pV->axlewidth = fabsf(pV->wheel[0].vCR2W.x - pV->wheel[1].vCR2W.x);
    } else if (pV->noOfWheels == 2) {
        pV->axlelength = fabsf(pV->wheel[0].vCR2W.z - pV->wheel[1].vCR2W.z);
        pV->axlewidth = 1.0f;
    } else {
        dprintf("%d wheels to sort", pV->noOfWheels);
    }

    VehCalculateSlips(pV);
    VehWeightTransfer(pV);
    VehXWheelDrive(pV);
    VehCalculateGear(pV);
    VehEngineEngine(pV, timeSlice);
    VehCreateForces(pV, timeSlice);
    VehApplyForces(pV, timeSlice);
    VehInverseKinetics(pV, timeSlice);

    if (gGameVar.mode != GAME_MODE_REPLAY && gGameVar.countDownStartUS == 0 && !pV->bRepairing) {
        // the wheel of the pad has no resistance while the steered wheels are in the air
        uTouch = 0;
        for (i = 0; i < pV->noOfWheels; i++) {
            if (pV->wheel[i].bSteerable) {
                if (pV->wheel[i].ground) {
                    uTouch++;
                }
            }
        }
        if (uTouch == 0) {
            InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_NOCENTERING, 255, 0);
        }

        // the ground under the wheels, and how much they skid
        {
            u32 l;

            k = l = 0;
            f = 0.0f;
            for (i = 0; i < 4; i++) {
                if (pV->wheel[i].pmWheel.bContact) {
                    k += rumble[pV->wheel[i].pmWheel.sMatD.CMatR].force;
                    l += rumble[pV->wheel[i].pmWheel.sMatD.CMatR].grip;
                    if (pV->wheel[i].fSkidiness > 10.0f) {
                        f += pV->wheel[i].fSkidiness;
                    }
                }
            }
            if (f != 0.0f) {
                InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_SCRAPE, (int) (f * 4.0f), -1);
            }

            f = CapMe(pB->fSpeed, 32.0f);
            k = k * (f / 32.0f);
            pV->uRumble = k;
            if (k) {
                if (pV->bWheel) {
                    InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_SCRAPE, RandomGetNDRange2(0, k), 0);
                } else {
                    InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_ABRASION, RandomGetNDRange2(0, k), 0);
                }
            }

            if (pV->uWheelsOnGround) {
                k = pB->fLean * 600.0f;
                k = iCapMe(k, 127);
                InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_OFFSETCENTER, l, k);

                if (pV->fSpringMoveDist > 0.5f) {
                    f = CapMe(fabsf(pV->fSpringMoveDist * 100.0f), 255.0f);
                    InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_IMPACT, (int) f, -127);
                }
            }

            if (pV->fDamageRumbleFeedbackCountdown > 0) {
                pV->fDamageRumbleFeedbackCountdown--;
                if (pV->fDamageRumbleFeedbackCountdown <= 0) {
                    pV->fDamageRumbleFeedbackCountdown = 0;
                }
            }

            // a collision, if it is stronger than the last one
            f = sqrtf(pV->fBodyCollisionForceMagnitude);
            if (f > 20.0f) {
                f *= 0.2f;
                f = CapMe(f, 191.0f);
                f += 64.0f;
                if (f > pV->fLastAccelDiffMag) {
                    InputPadPlayEffect(pV->uInputPad, PAD_EFFECT_COLLISION, (int) f, -127);
                    pV->fLastAccelDiffMag = f;
                    pV->fDamageRumbleFeedbackCountdown = 50;
                }
            } else {
                pV->fLastAccelDiffMag = 0.0f;
            }
        }
    }

    timePassed += timeSlice;
}

/*
================
PhysicsPostTick

Moves the vehicle and all its point masses out of what its body is in
================
*/
void PhysicsPostTick(sVehiclePhysics *pVehPhys, f32 timeSlice)
{
    int i;

    Vec3_AddEq(&pVehPhys->Body.vPosition, &pVehPhys->vBodyColExtractionVec);

    for (i = 0; i < 4; i++) {
        Vec3_AddEq(&pVehPhys->wheel[i].pmBody.vPosition, &pVehPhys->vBodyColExtractionVec);
        Vec3_AddEq(&pVehPhys->wheel[i].pmWheel.vPosition, &pVehPhys->vBodyColExtractionVec);
    }
}

/*
================
ControlDampedInput

Steps a control input toward its target with bounded velocity and acceleration, scaling both limits by scaleDown when returning toward zero.
Updates *pLastChange with the step taken and returns the new value clamped to [-1, 1]
================
*/
f32 ControlDampedInput(f32 input, f32 current, f32 *pLastChange, sLowPassFilter *pFilter, f32 scaleDown)
{
    f32 steps;
    u32 isteps;
    f32 delta;
    f32 absChange;
    f32 change;
    f32 minMove;
    f32 sign;
    u32 triSteps;
    f32 speedLimit;
    f32 accelLimit;

    speedLimit = pFilter->primary;
    accelLimit = pFilter->secondary;

    if (current > 0.0f && input < current) {
        speedLimit *= scaleDown;
        accelLimit *= scaleDown;
    } else if (current < 0.0f && input > current) {
        speedLimit *= scaleDown;
        accelLimit *= scaleDown;
    }

    change = *pLastChange;
    absChange = fabsf(change);
    delta = input - current;
    steps = absChange / accelLimit;
    sign = change < 0.0f ? -1.0f : 1.0f;

    isteps = (s32) steps;
    triSteps = (isteps * isteps + isteps) / 2;

    minMove = isteps * change;
    minMove += sign * accelLimit * (steps - triSteps);

    if (change > 0.0f && delta < minMove) {
        change = MAXF(0.0f, change - accelLimit);
    }

    if (change < 0.0f && delta > minMove) {
        change = MINF(0.0f, change + accelLimit);
    }

    if (delta > 0.0f && delta > minMove) {
        change += accelLimit;
        if (change > delta) {
            change = delta;
        }
    }

    if (delta < 0.0f && delta < minMove) {
        change -= accelLimit;
        if (change < delta) {
            change = delta;
        }
    }

    if (delta == 0.0f) {
        change = 0.0f;
    }

    change = MAXF(-speedLimit, MINF(change, speedLimit));

    current += change;
    current = MAXF(-1.0f, MINF(1.0f, current));

    *pLastChange = change;

    return current;
}

f32 gBikeReverseSpeed = 2.0f;
f32 gWaterDrag = 4.0f;

/*
================
PointMassUpdate

Moves a point mass by one time step with the forces and moments on it. Then clears them, and adds those that don't depend on others: gravity, the air
and the ground. Its speed can't be higher than what the vehicle reaches
================
*/
void PointMassUpdate(sVehiclePhysics *pV, sPointMass *pPM, f32 timeSlice, u32 uId, f32 fAccel)
{
    sVec3 vDragVector, vAngularDragVector;
    sVec3 u;
    sVec3 vRRFactor;
    f32 fMassInverse, fMag, fG, fScale;
    sQtn q;

    fMassInverse = 1.0f / pPM->fMass;
    pPM->vAcceleration = pPM->vForces;
    Vec3_Scale(&pPM->vAcceleration, fMassInverse);
    u = pPM->vMoments;
    Vec3_Scale(&u, fMassInverse);
    pPM->vAngularAcceleration = u;

    if (!pPM->bContact && pPM->vAcceleration.y > 600.0f) {
        pPM->vAcceleration.y = 600.0f;
    }
    Vec3_ScaleAdd(&pPM->vVelocity, &pPM->vAcceleration, timeSlice);
    Vec3_ScaleAdd(&pPM->vAngularVelocity, &pPM->vAngularAcceleration, timeSlice);
    if (!pPM->bContact && pPM->vVelocity.y > 15.0f) {
        pPM->vVelocity.y = 15.0f;
    }

    // it rolls to a halt when the engine doesn't drive it
    fMag = Vec3_LenXZ(&pPM->vVelocity);
    fG = Vec3_LenXZ(&pPM->vAcceleration);    // nothing reads this length: fG is set again first
    if (fMag < 16.0f && fMag != 0.0f && pPM->bContact) {
        if (pV->acceleration == 0.0f || pV->gearratio == 0.0f) {
            vRRFactor = pPM->vVelocity;
            vRRFactor.y = 0.0f;
            if (pV && pV->nVehType != nVehBike) {
                if (pV->nVehType == nVehTruck) {
                    fScale = 50.0f;
                } else {
                    fScale = 20.0f;
                }
            } else {
                fScale = 20.0f;
            }
            Vec3_Scale(&vRRFactor, fScale / fMag * timeSlice);
            Vec3_SubEq(&pPM->vVelocity, &vRRFactor);
        }
    }

    pPM->vOldPosition = pPM->vPosition;
    Vec3_ScaleAdd(&pPM->vPosition, &pPM->vVelocity, timeSlice);
    Qtn_MulVecTo(&q, &pPM->qOrientation, &pPM->vAngularVelocity);
    Qtn_Scale(&q, timeSlice * 0.5f);
    Qtn_SubEq(&pPM->qOrientation, &q);

    // the forces for the next step
    pPM->vForceChange = pPM->vForces;
    Vec3_Zero(&pPM->vForces);
    Vec3_Zero(&pPM->vMoments);
    Vec3_Zero(&pPM->vSpringChange);

    pPM->vForces.y = -pPM->fMass * gNormalGravity;
    if (!pPM->bContact) {
        pPM->vForces.y = -pPM->fMass * gFlightGravity;
    }

    // the air
    vDragVector = pPM->vVelocity;
    Vec3_Neg(&vDragVector);
    Vec3_Normalise(&vDragVector);
    pPM->fVelocityMag = Vec3_Len(&pPM->vVelocity);
    fScale = pPM->fVelocityMag * pPM->fVelocityMag;
    fScale *= pPM->fAirResistance;
    Vec3_Scale(&vDragVector, fScale);
    Vec3_AddEq(&pPM->vForces, &vDragVector);

    // the ground
    if (pPM->bContact) {
        vDragVector = pPM->vVelocity;
        if (pPM->sMatD.fOVerRideFriction != 0.0f) {
            Vec3_Scale(&vDragVector, -pPM->sMatD.fOVerRideFriction * 80.0f);
        } else {
            Vec3_Scale(&vDragVector, -pPM->sMatD.fCurrentFriction * 80.0f);
        }
        Vec3_AddEq(&pPM->vForces, &vDragVector);
    }

    // no faster than the vehicle can go here
    {
        f32 fCap;

        fMag = Vec3_LenXZ(&pV->Body.vVelocity);
        if (pV->Body.vVelocityBody.z < 0.0f) {
            if (pV->nVehType == nVehBike) {
                fCap = gBikeReverseSpeed;
            } else {
                fCap = pV->fTopReverseSpeedUsed;
            }
        } else if (pV->uWheelsOnGround == 0) {
            fCap = pV->fGroundSpeed;
        } else if (pPM->bInWater) {
            fG = 18.5f;
            fCap = pV->Body.fSpeed;
            if (fCap > fG) {
                fCap -= 0.5f;
            } else {
                fCap = fG;
            }
        } else {
            fCap = (pV->fTopSpeedUsed - pV->fTopSpeedUsed * 0.66f * pV->damLevelEngine) / pV->fGearRatioScaleSpeed;
        }
        if (fMag > fCap) {
            fG = fCap / fMag;
            pPM->vVelocity.x *= fG;
            pPM->vVelocity.z *= fG;
        }
    }

    // the air against the rotation
    vAngularDragVector = pPM->vAngularVelocity;
    Vec3_Neg(&vAngularDragVector);
    Vec3_Normalise(&vAngularDragVector);
    fMag = Vec3_Mag(&pPM->vAngularVelocity);
    Vec3_Scale(&vAngularDragVector, fMag * fMag * pPM->fAirResistance * 2.0f * 2.0f * 2.0f);
    Vec3_AddEq(&pPM->vMoments, &vAngularDragVector);

    Qtn_Normalise(&pPM->qOrientation);
}

/*
================
SpringUpdate

Pulls or pushes the two point masses of a spring by its length and by how fast that changes. The springs from 6 on are the suspension of the wheels:
they get softer with the damage to the wheel, and are shorter for some vehicles
================
*/
void SpringUpdate(sSpring *pSP, sRigidBody *pR, u32 uId, sVehiclePhysics *pV)
{
    sVec3 vDeltaP, vDeltaV;
    sVec3 vSpringForce;
    sVec3 vSpringForce2;    // unused in the original as well
    sPointMass *pPM1, *pPM2;
    f32 fHterm, fDterm;
    f32 fDist;
    f32 fScale;
    f32 rsDiff;
    sVec3 vel1, vel2;    // unused in the original as well

    pPM1 = pSP->pP1;
    pPM2 = pSP->pP2;

    // the length, in the body's own directions
    Vec3_Sub(&vDeltaP, &pPM1->vPosition, &pPM2->vPosition);
    Qtn_RotVec(&vDeltaP, &pR->qOrientationInverse, &vDeltaP);
    pSP->fOldDeltaP = pSP->fDeltaP;
    pSP->fDeltaP = Vec3_Len(&vDeltaP);
    fScale = 1.0f;
    if (uId >= 6 && uId <= 9) {
        SoundSpringUpdate(pSP->fDist, pSP->fDeltaP, pR, pV);
        rsDiff = 1.0f - pV->wheel[uId - 6].damSuspension * 0.5f;
        pSP->fDist = pSP->fDeltaP;
        fDist = pSP->fDist - pSP->fRestLen / pV->fSuspensionRatio;
        fScale = pV->fSuspensionRatio;
    } else {
        rsDiff = 1.0f;
        pSP->fDist = pSP->fDeltaP;
        fDist = pSP->fDist - pSP->fRestLen;
    }

    // the spring's own force, and the damping
    fHterm = fDist * pSP->fKs * fScale;
    Vec3_Sub(&vDeltaV, &pPM1->vVelocity, &pPM2->vVelocity);
    Qtn_RotVec(&vDeltaV, &pR->qOrientationInverse, &vDeltaV);
    fDterm = Vec3_Dot(&vDeltaV, &vDeltaP) * fScale * (pSP->fKd * rsDiff) / pSP->fDist;

    vSpringForce = vDeltaP;
    Vec3_Normalise(&vSpringForce);
    if (!pSP->uxC) {
        vSpringForce.x = 0.0f;
    }
    if (!pSP->uyC) {
        vSpringForce.y = 0.0f;
    }
    if (!pSP->uzC) {
        vSpringForce.z = 0.0f;
    }
    Qtn_RotVec(&vSpringForce, &pR->qOrientation, &vSpringForce);
    Vec3_Scale(&vSpringForce, -(fHterm + fDterm));

    pSP->vF1 = vSpringForce;
    Vec3_AddEq(&pPM1->vForces, &pSP->vF1);
    Vec3_AddEq(&pPM1->vSpringChange, &pSP->vF1);
    Vec3_SubEq(&pPM2->vForces, &pSP->vF1);
    Vec3_SubEq(&pPM2->vSpringChange, &pSP->vF1);
}

f32 gHackKs = 70000.0f;
f32 gHackKd = 7000.0f;
f32 gHackDiv = -5.0f;

/*
================
PointMassCatchUpWheels

Pulls each wheel and the corner of the body above it together, as a damped spring would, but only sideways and lengthways: up and down the suspension
works
================
*/
void PointMassCatchUpWheels(sVehiclePhysics *pV, f32 timeSlice)
{
    sVec3 v;
    sVec3 v2;
    sVec3 v3;
    sVec3 vDeltaV;
    sVec3 vDeltaP;
    f32 fHterm, fDterm;
    sVec3 vMin;    // unused in the original as well
    sVec3 vMax;    // unused in the original as well
    u32 i;        // our name

    for (i = 0; i < 4; i++) {
        // the distance without the part along the body's vertical axis
        v = pV->wheel[i].pmBody.vPosition;
        v2 = pV->wheel[i].pmWheel.vPosition;
        Vec3_Sub(&v3, &v, &v2);
        Vec3_ScaleAdd(&v, (sVec3 *) &pV->Body.mOrientation.Yx, -Vec3_Dot(&v3, (sVec3 *) &pV->Body.mOrientation.Yx));
        Vec3_Sub(&vDeltaP, &v, &v2);

        // the same for the velocities
        v = pV->wheel[i].pmBody.vVelocity;
        v2 = pV->wheel[i].pmWheel.vVelocity;
        Vec3_Sub(&v3, &v, &v2);
        Vec3_ScaleAdd(&v, (sVec3 *) &pV->Body.mOrientation.Yx, -Vec3_Dot(&v3, (sVec3 *) &pV->Body.mOrientation.Yx));
        Vec3_Sub(&vDeltaV, &v, &v2);

        fHterm = Vec3_Len(&vDeltaP) * gHackKs;
        fDterm = Vec3_Len(&vDeltaV) * gHackKd;

        v = vDeltaP;
        Vec3_Normalise(&v);
        Vec3_Scale(&v, -fHterm);
        v2 = vDeltaV;
        Vec3_Normalise(&v2);
        Vec3_Scale(&v2, -fDterm);
        Vec3_AddEq(&v, &v2);

        Vec3_Scale(&v, timeSlice / pV->wheel[i].pmWheel.fMass / gHackDiv);
        Vec3_AddEq(&pV->wheel[i].pmWheel.vVelocity, &v);
        pV->wheel[i].pmWheel.vWheelCatchUp = v;
        Vec3_Scale(&v, -0.1f);
        Vec3_AddEq(&pV->wheel[i].pmBody.vVelocity, &v);
        pV->wheel[i].pmBody.vWheelCatchUp = v;
    }
}

/*
================
MassConstrain

Does nothing with the difference that it works out
================
*/
void MassConstrain(sVehiclePhysics *pV, sPointMass *sPM)
{
    sVec3 v;
    sVec3 v2;    // unused in the original as well
    sVec3 v3;    // unused in the original as well

    Vec3_Sub(&v, &pV->Body.vPosition, &sPM->vPosition);
}

sBodyColConstants gBodyCol = { false, 0.1f, 0.8f, 0.5f, 0.2f, 750.0f, 0.1f, 0.7f, 0.3f, 3.0f, 0.2f, 0.1f, 0.5f };

/*
================
CarPhysicsInitBodySpheres

Fills a vehicle's body with spheres for the collisions, from the boxes around its lower and its upper part. A motorbike gets five in a row and one for
the rider, the others get rows along the edges of both boxes, and trucks four more small ones at the bottom. Returns the number of spheres
================
*/
int CarPhysicsInitBodySpheres(sVehiclePhysics *pV, sDakColSphere *pSphereList, int maxSpheres, sVec3 *pTopMin, sVec3 *pTopMax, sVec3 *pBotMin,
        sVec3 *pBotMax)
{
    float r;
    float dx, dz;
    float w, h, l;
    float cx, cy, cz;
    int i;
    int sphereNo;

    sphereNo = 0;

    if (pV->nVehType == nVehBike) {
        cx = (pBotMax->x + pBotMin->x) * 0.5f;
        cy = (pBotMax->y + pBotMin->y) * 0.5f;
        cz = (pBotMax->z + pBotMin->z) * 0.5f;
        h = pBotMax->y - pBotMin->y;
        l = pBotMax->z - pBotMin->z;
        r = h * 0.5f;

        dz = (l - r * 2.0f) / 4.0f;
        for (i = 0; i < 5; i++) {
            pSphereList[sphereNo].r = r;
            Vec3_Set(&pSphereList[sphereNo++].pos, cx, cy, cz + dz * (i - 2));
        }

        cx = (pTopMax->x + pTopMin->x) * 0.5f;
        cy = (pTopMax->y + pTopMin->y) * 0.5f;
        cz = (pTopMax->z + pTopMin->z) * 0.5f;
        h = pTopMax->y - pTopMin->y;
        r = h * 0.5f;
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx, cy, cz);

        // two without a size
        pSphereList[sphereNo].r = 0.0f;
        Vec3_Set(&pSphereList[sphereNo++].pos, 0.0f, 0.0f, 0.0f);
        pSphereList[sphereNo].r = 0.0f;
        Vec3_Set(&pSphereList[sphereNo++].pos, 0.0f, 0.0f, 0.0f);

        return sphereNo;
    }

    // the lower box: front, sides, back
    cx = (pBotMax->x + pBotMin->x) * 0.5f;
    cy = (pBotMax->y + pBotMin->y) * 0.5f;
    cz = (pBotMax->z + pBotMin->z) * 0.5f;
    w = pBotMax->x - pBotMin->x;
    h = pBotMax->y - pBotMin->y;
    l = pBotMax->z - pBotMin->z;
    r = h * 0.5f;

    dx = (w - r * 2.0f) / 2.0f;
    for (i = 0; i < 3; i++) {
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx + dx * (i - 1), cy, pBotMax->z - r);
    }

    dz = (l - r * 2.0f) / 4.0f;
    for (i = 0; i < 3; i++) {
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, pBotMin->x + r, cy, cz + dz * (i - 1));
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, pBotMax->x - r, cy, cz + dz * (i - 1));
    }

    dx = (w - r * 2.0f) / 2.0f;
    for (i = 0; i < 3; i++) {
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx + dx * (i - 1), cy, pBotMin->z + r);
    }

    // the upper box
    cx = (pTopMax->x + pTopMin->x) * 0.5f;
    cy = (pTopMax->y + pTopMin->y) * 0.5f;
    cz = (pTopMax->z + pTopMin->z) * 0.5f;
    w = pTopMax->x - pTopMin->x;
    h = pTopMax->y - pTopMin->y;
    l = pTopMax->z - pTopMin->z;
    r = h * 0.5f;

    dx = (w - r * 2.0f) / 2.0f;
    for (i = 0; i < 3; i++) {
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx + dx * (i - 1), cy, pTopMax->z - r);
    }

    dz = (l - r * 2.0f) / 6.0f;
    for (i = 0; i < 2; i++) {
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, pTopMin->x + r, cy, cz - dz * (i * 2 - 1));
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, pTopMax->x - r, cy, cz - dz * (i * 2 - 1));
    }

    dx = (w - r * 2.0f) / 2.0f;
    for (i = 0; i < 3; i++) {
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx + dx * (i - 1), cy, pTopMin->z + r);
    }

    // two of the trucks are lower at the back of the upper box
    if (pV->uModel == GAME_TRUCK_TATRA || pV->uModel == GAME_TRUCK_KAMAZ) {
        for (i = sphereNo - 5; i < sphereNo; i++) {
            pSphereList[i].pos.y -= 0.5f;
        }
        if (pV->uModel == GAME_TRUCK_KAMAZ) {
            for (i = sphereNo - 2; i < sphereNo; i++) {
                pSphereList[i].pos.y += 0.15f;
            }
        }
    }

    // the corners of a truck's bottom
    if (pV->nVehType == nVehTruck) {
        cx = (pBotMax->x + pBotMin->x) * 0.5f;
        cy = (pBotMax->y + pBotMin->y) * 0.5f;
        cz = (pBotMax->z + pBotMin->z) * 0.5f;
        w = pBotMax->x - pBotMin->x;
        h = pBotMax->y - pBotMin->y;
        l = pBotMax->z - pBotMin->z;
        r = 0.4f;

        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx - w * 0.5f + r, cy - h * 0.5f + 0.2f, cz + l * 0.5f - r);
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx + w * 0.5f - r, cy - h * 0.5f + 0.2f, cz + l * 0.5f - r);
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx - w * 0.5f + r, cy - h * 0.5f + 0.2f, cz - l * 0.5f + r);
        pSphereList[sphereNo].r = r;
        Vec3_Set(&pSphereList[sphereNo++].pos, cx + w * 0.5f - r, cy - h * 0.5f + 0.2f, cz - l * 0.5f + r);
    }

    return sphereNo;
}

/*
================
CarNoFromPhys

The number of the vehicle that a physics record belongs to, or -1 when it isn't part of one
================
*/
static int CarNoFromPhys(sVehiclePhysics *pVehPhys)
{
    int carNo = ((u32) pVehPhys - (u32) &gVehicleVar.Vehicle[0].vehPhysics) / sizeof(sVehicle);    // our name

    return pVehPhys == &gVehicleVar.Vehicle[carNo].vehPhysics ? carNo : -1;
}

/*
================
CollideCarCarSpheres

Collides the spheres of a vehicle's body with those of the other vehicles nearby, and adds what it finds to the vehicle's reports. The number of the
other vehicle's sphere stands in the report's type, with the highest bit set. Returns how many reports there are now
================
*/
static int CollideCarCarSpheres(sVehiclePhysics *pVehPhys1)
{
    sVec3 sphereWPos1[26];
    sVec3 sphereWPos2[26];
    sVehiclePhysics *pVehPhys2;
    sVehicle *pVeh2;
    sVec3 dir;
    float r, d, r2, d2;
    float dx, dy, dz;
    int i, j, k;
    int numCols;

    for (i = 0; i < gVehicleVar.vehicleNumActive; i++) {
        pVeh2 = &gVehicleVar.Vehicle[i];
        if (pVeh2->controlMode != VEHICLE_CONTROL_AINEAR && pVeh2->controlMode != VEHICLE_CONTROL_PLAYER) {
            continue;
        }
        pVehPhys2 = &pVeh2->vehPhysics;
        if (pVehPhys2 == pVehPhys1) {
            continue;
        }
        d2 = Vec3_SquareDistance(&pVehPhys1->Body.vPosition, &pVehPhys2->Body.vPosition);
        if (d2 > 7.0f * 7.0f) {
            continue;
        }

        for (j = 0; j < pVehPhys1->numBodySpheres; j++) {
            Vec3_MulMat(&sphereWPos1[j], &pVehPhys1->bodySphereList[j].pos, &pVehPhys1->Body.mOrientation);
            Vec3_AddEq(&sphereWPos1[j], &pVehPhys1->Body.vPosition);
        }
        for (k = 0; k < pVehPhys2->numBodySpheres; k++) {
            Vec3_MulMat(&sphereWPos2[k], &pVehPhys2->bodySphereList[k].pos, &pVehPhys2->Body.mOrientation);
            Vec3_AddEq(&sphereWPos2[k], &pVehPhys2->Body.vPosition);
        }

        for (j = 0; j < pVehPhys1->numBodySpheres; j++) {
            for (k = 0; k < pVehPhys2->numBodySpheres; k++) {
                r = pVehPhys1->bodySphereList[j].r + pVehPhys2->bodySphereList[k].r;
                dx = sphereWPos2[k].x - sphereWPos1[j].x;
                if (fabsf(dx) > r) {
                    continue;
                }
                dz = sphereWPos2[k].z - sphereWPos1[j].z;
                if (fabsf(dz) > r) {
                    continue;
                }
                dy = sphereWPos2[k].y - sphereWPos1[j].y;
                if (fabsf(dy) > r) {
                    continue;
                }
                r2 = r * r;
                d2 = dx * dx + dy * dy + dz * dz;
                if (d2 > r2) {
                    continue;
                }
                d = r - sqrtf(d2);
                Vec3_Sub(&dir, &pVehPhys1->Body.vPosition, &pVehPhys2->Body.vPosition);
                Vec3_Normalise(&dir);

                numCols = pVehPhys1->numColReports;
                if (numCols < 32) {
                    pVehPhys1->colReportList[numCols].dir = dir;
                    pVehPhys1->colReportList[numCols].penetration = d;
                    pVehPhys1->colReportList[numCols].sphereNo = j;
                    pVehPhys1->colReportList[numCols].type = k | 0x80000000;
                    pVehPhys1->colReportList[numCols].ptr = pVehPhys2;
                    pVehPhys1->numColReports++;
                }
            }
        }
    }

    return pVehPhys1->numColReports;
}

/*
================
CombineSphereColReports

Makes one collision of those that follow each other and belong to the same sphere, and takes out those with bushes, water and the like: a report that
doesn't count any more has the sphere -1. Returns the number of spheres that collide
================
*/
static int CombineSphereColReports(int numCols, sDakColSphereReport *pColReport)
{
    int i, j, k;
    int numSphereContacts;
    sVec3 vec;
    float f;

    numSphereContacts = 0;

    for (i = 0; i < numCols; i++) {
        if (pColReport[i].type >= COLMAT_BUSHES && pColReport[i].type <= COLMAT_VOIDED) {
            pColReport[i].sphereNo = -1;
        } else {
            // BUG: looks at the report behind the last one, and the loop below leaves out the last of the sphere's reports
            for (k = i; k < numCols && pColReport[k + 1].sphereNo == pColReport[i].sphereNo; k++) {
            }

            for (j = i + 1; j < k; j++) {
                Vec3_ScaleCopy(&vec, &pColReport[i].dir, pColReport[i].penetration);
                Vec3_ScaleAdd(&vec, &pColReport[j].dir, pColReport[j].penetration);
                f = Vec3_Dot(&pColReport[i].dir, &pColReport[j].dir) + 1.0f;
                if (f < 0.707f) {
                    f = 0.707f;
                }
                Vec3_Scale(&vec, 1.0f / f);

                f = Vec3_Len(&vec);
                Vec3_ScaleCopy(&pColReport[i].dir, &vec, 1.0f / f);
                pColReport[i].penetration = f;
                pColReport[j].sphereNo = -1;
            }
            i = k;
            numSphereContacts++;
        }
    }

    return numSphereContacts;
}

/*
================
FindPrimaryCollision

The number of the collision in which the vehicle moves fastest against what it hits, or -1 when it moves away from all of them. The speed of another
vehicle counts, too
================
*/
static int FindPrimaryCollision(sVehiclePhysics *pVehPhys, int numCols, sDakColSphere *pSphereList, sDakColSphereReport *pColReport)
{
    float fastestCol, f;
    int colNo, sphereNo;
    int fastestColNo;
    sVec3 dir, localpos, vel;
    sVec3 carCOMOffset;

    Vec3_Sub(&carCOMOffset, &pVehPhys->Body.vPosition, &pVehPhys->vRobCenterOfMass);
    Vec3_MulMatTransp(&carCOMOffset, &carCOMOffset, &pVehPhys->Body.mOrientation);

    fastestColNo = -1;
    fastestCol = 0.0f;
    for (colNo = 0; colNo < numCols; colNo++) {
        sphereNo = pColReport[colNo].sphereNo;
        if (sphereNo != -1) {
            // the point of contact in the body's own space, and how fast it moves
            Vec3_MulMatTransp(&dir, &pColReport[colNo].dir, &pVehPhys->Body.mOrientation);
            Vec3_ScaleCopy(&localpos, &dir, -(pSphereList[sphereNo].r - pColReport[colNo].penetration));
            Vec3_AddEq(&localpos, &pSphereList[sphereNo].pos);
            Vec3_AddEq(&localpos, &carCOMOffset);
            Vec3_Cross(&vel, &pVehPhys->Body.vRealBodyAngularVelocity, &localpos);
            Vec3_MulMat(&vel, &vel, &pVehPhys->Body.mOrientation);
            Vec3_AddEq(&vel, &pVehPhys->Body.vVelocity);
            f = -Vec3_Dot(&vel, &pColReport[colNo].dir);

            if (pColReport[colNo].type < 0) {
                // the same for the other vehicle
                sVehiclePhysics *pVehPhys2;
                sDakColSphere *pSphereList2;
                sVec3 localpos2, dir2, vel2;
                sVec3 carCOMOffset2;
                int sphereNo2;

                pVehPhys2 = pColReport[colNo].ptr;
                sphereNo2 = pColReport[colNo].type & 0xFFFF;
                pSphereList2 = pVehPhys->bodySphereList;    // BUG: the spheres of the first vehicle, not of the second

                Vec3_Sub(&carCOMOffset2, &pVehPhys2->Body.vPosition, &pVehPhys2->vRobCenterOfMass);
                Vec3_MulMatTransp(&carCOMOffset2, &carCOMOffset, &pVehPhys2->Body.mOrientation);    // BUG: turns the first vehicle's offset
                Vec3_MulMatTransp(&dir2, &pColReport[colNo].dir, &pVehPhys2->Body.mOrientation);
                Vec3_Neg(&dir2);
                Vec3_ScaleCopy(&localpos2, &dir2, -(pSphereList2[sphereNo2].r - pColReport[colNo].penetration));
                Vec3_AddEq(&localpos2, &pSphereList2[sphereNo2].pos);
                Vec3_AddEq(&localpos2, &carCOMOffset2);
                Vec3_Cross(&vel2, &pVehPhys2->Body.vRealBodyAngularVelocity, &localpos2);
                Vec3_MulMat(&vel2, &vel2, &pVehPhys2->Body.mOrientation);
                Vec3_AddEq(&vel2, &pVehPhys2->Body.vVelocity);
                f += Vec3_Dot(&vel2, &pColReport[colNo].dir);
            }

            if (f > fastestCol) {
                fastestCol = f;
                fastestColNo = colNo;
            }
        }
    }

    return fastestColNo;
}

/*
================
CarPhysicsCalcRobCentreOfMass

Works out the mass of the body and its centre from the four point masses at its corners
================
*/
void CarPhysicsCalcRobCentreOfMass(sVehiclePhysics *pVehPhys)
{
    sVec3 carPos;
    float m;
    float carMass;
    int i;

    carMass = 0.0f;
    Vec3_Set(&carPos, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        m = pVehPhys->wheel[i].pmBody.fMass;
        carMass += m;
        Vec3_ScaleAdd(&carPos, &pVehPhys->wheel[i].pmBody.vPosition, m);
    }
    Vec3_Scale(&carPos, 1.0f / carMass);
    pVehPhys->fRobCarBodyMass = carMass;
    pVehPhys->vRobCenterOfMass = carPos;
}

float maxSaneColForce = 1000000.0f;
float maxSaneColTorque = 1000000.0f;

/*
================
CarPhysicsBodyCollision

Finds what the spheres of a vehicle's body touch, the ground as well as other vehicles, and works out the force and the torque from it: an impulse for
the fastest collision, and for each sphere a force out of the ground and friction. Leaves the shortest way out of the ground in vBodyColExtractionVec
================
*/
static void CarPhysicsBodyCollision(sVehiclePhysics *pVehPhys, f32 timeSlice, bool Player)
{
    sDakColSphere *pSphereList;
    sDakColSphereReport *pColReport;
    int sphereNo, fastestColNo, colNo;
    float dt;
    float f, d;
    float impMag;
    float carMass;
    int numSphereContacts;
    sVec3 localpos, dir, vel;
    sVec3 force, torque;
    sVec3 colForce, colTorque;
    sVec3 extractionVec;
    sVec3 carCOMOffset;
    bool bCarCar;
    int numCols;    // our name
    float len;      // our name

    dt = timeSlice;

    CarPhysicsCalcRobCentreOfMass(pVehPhys);
    carMass = pVehPhys->fRobCarBodyMass;
    Vec3_Sub(&carCOMOffset, &pVehPhys->Body.vPosition, &pVehPhys->vRobCenterOfMass);
    Vec3_MulMatTransp(&carCOMOffset, &carCOMOffset, &pVehPhys->Body.mOrientation);

    pVehPhys->fBodyCollisionForceMagnitude = 0.0f;
    Vec3_Zero(&pVehPhys->vBodyCollisionForce);
    Vec3_Zero(&pVehPhys->vBodyCollisionPosition);
    pVehPhys->bBodyCollisionCarCar = false;

    pSphereList = pVehPhys->bodySphereList;
    pColReport = pVehPhys->colReportList;
    pVehPhys->numColReports = DakCollideSphereList(pVehPhys, pSphereList, pVehPhys->numBodySpheres, &pVehPhys->Body.vPosition,
            &pVehPhys->Body.mOrientation, pColReport, 32);
    numCols = pVehPhys->numColReports = CollideCarCarSpheres(pVehPhys);

    if (gBodyCol.bDisable) {
        return;
    }

    numSphereContacts = CombineSphereColReports(numCols, pColReport);
    fastestColNo = FindPrimaryCollision(pVehPhys, numCols, pSphereList, pColReport);

    Vec3_Set(&colForce, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&colTorque, 0.0f, 0.0f, 0.0f);

    if (fastestColNo >= 0) {
        colNo = fastestColNo;
        sphereNo = pColReport[colNo].sphereNo;

        // the point of contact in the body's own space, and how fast it moves
        Vec3_MulMatTransp(&dir, &pColReport[colNo].dir, &pVehPhys->Body.mOrientation);
        Vec3_ScaleCopy(&localpos, &dir, -(pSphereList[sphereNo].r - pColReport[colNo].penetration));
        Vec3_AddEq(&localpos, &pSphereList[sphereNo].pos);
        Vec3_AddEq(&localpos, &carCOMOffset);
        Vec3_Cross(&vel, &pVehPhys->Body.vRealBodyAngularVelocity, &localpos);
        Vec3_MulMat(&vel, &vel, &pVehPhys->Body.mOrientation);
        Vec3_AddEq(&vel, &pVehPhys->Body.vVelocity);
        f = -Vec3_Dot(&vel, &pColReport[colNo].dir);

        if (pColReport[colNo].type < 0) {
            // the same for the other vehicle
            sVehiclePhysics *pVehPhys2;
            sVec3 localpos2, dir2, vel2;
            sVec3 carCOMOffset2;
            int sphereNo2;
            float f2;    // our name

            pVehPhys2 = pColReport[colNo].ptr;
            sphereNo2 = pColReport[colNo].type & 0xFFFF;
            Vec3_Sub(&carCOMOffset2, &pVehPhys2->Body.vPosition, &pVehPhys2->vRobCenterOfMass);
            Vec3_MulMatTransp(&carCOMOffset2, &carCOMOffset, &pVehPhys2->Body.mOrientation);    // BUG: turns the first vehicle's offset
            Vec3_MulMatTransp(&dir2, &pColReport[colNo].dir, &pVehPhys2->Body.mOrientation);
            Vec3_Neg(&dir2);
            // BUG: takes the spheres of the first vehicle, not those of the second
            Vec3_ScaleCopy(&localpos2, &dir2, -(pSphereList[sphereNo2].r - pColReport[colNo].penetration));
            Vec3_AddEq(&localpos2, &pSphereList[sphereNo2].pos);
            Vec3_AddEq(&localpos2, &carCOMOffset2);
            Vec3_Cross(&vel2, &pVehPhys2->Body.vRealBodyAngularVelocity, &localpos2);
            Vec3_MulMat(&vel2, &vel2, &pVehPhys2->Body.mOrientation);
            Vec3_AddEq(&vel2, &pVehPhys2->Body.vVelocity);
            f2 = Vec3_Dot(&vel2, &pColReport[colNo].dir);
            if (f + f2 > 0.0f) {
                impMag = (1.0f + gBodyCol.colCarCoefRest) * (f + f2) * carMass / (dt * 2.0f);
            } else {
                impMag = 0.0f;
            }
            pVehPhys->bBodyCollisionCarCar = true;
        } else {
            if (f > 0.0f) {
                impMag = (1.0f + gBodyCol.colCoefRest) * f * carMass / dt;
            }
        }

        Vec3_ScaleCopy(&force, &pColReport[colNo].dir, impMag * gBodyCol.impMagScale);
        Vec3_AddEq(&colForce, &force);
        Vec3_MulMatTransp(&force, &force, &pVehPhys->Body.mOrientation);
        pVehPhys->fBodyCollisionForceMagnitude = Vec3_Len(&force);
        pVehPhys->vBodyCollisionForce = force;
        pVehPhys->vBodyCollisionPosition = localpos;
        Vec3_Cross(&torque, &localpos, &force);
        Vec3_AddEq(&colTorque, &torque);
    }

    for (colNo = 0; colNo < numCols; colNo++) {
        sphereNo = pColReport[colNo].sphereNo;
        if (sphereNo != -1) {
            bCarCar = pColReport[colNo].type < 0;

            // the deeper it is in, the more it is pushed out
            d = pColReport[colNo].penetration;
            if (d > gBodyCol.maxColRepulseDepth) {
                d = gBodyCol.maxColRepulseDepth;
            }
            f = d * gBodyCol.colRepulsionConst * carMass / numSphereContacts;
            Vec3_ScaleCopy(&force, &pColReport[colNo].dir, f);
            Vec3_AddEq(&colForce, &force);

            Vec3_MulMatTransp(&dir, &pColReport[colNo].dir, &pVehPhys->Body.mOrientation);
            Vec3_ScaleCopy(&localpos, &dir, -(pSphereList[sphereNo].r - pColReport[colNo].penetration));
            Vec3_AddEq(&localpos, &pSphereList[sphereNo].pos);
            Vec3_AddEq(&localpos, &carCOMOffset);
            Vec3_MulMatTransp(&force, &force, &pVehPhys->Body.mOrientation);
            Vec3_Cross(&torque, &localpos, &force);
            Vec3_AddEq(&colTorque, &torque);

            Vec3_Cross(&vel, &pVehPhys->Body.vRealBodyAngularVelocity, &localpos);
            Vec3_MulMat(&vel, &vel, &pVehPhys->Body.mOrientation);
            Vec3_AddEq(&vel, &pVehPhys->Body.vVelocity);
            d = -Vec3_Dot(&vel, &pColReport[colNo].dir);
            if (d > 0.0f && !bCarCar) {
                // friction against the velocity along the surface
                Vec3_ScaleAdd(&vel, &pColReport[colNo].dir, d);
                len = Vec3_Len(&vel);
                if (len < gBodyCol.staticThresholdVel) {
                    f = len * gBodyCol.staticFricCoef * f / gBodyCol.staticThresholdVel;
                } else {
                    f = f * gBodyCol.kineticFricCoef;
                }
                if (pVehPhys->Body.mOrientation.Yy < 0.5f) {
                    // the vehicle lies on its side or on its roof
                    f *= gBodyCol.frictionFudge;
                } else if (fabsf(pColReport[colNo].dir.y) < 0.2f) {
                    // a wall
                    f *= gBodyCol.frictionFudge2;
                }
                Vec3_ScaleCopy(&force, &vel, -f);
                Vec3_AddEq(&colForce, &force);
                Vec3_MulMatTransp(&force, &force, &pVehPhys->Body.mOrientation);
                Vec3_Cross(&torque, &localpos, &force);
                Vec3_AddEq(&colTorque, &torque);
            }
        }
    }

    // the shortest way out of everything but other vehicles
    Vec3_Set(&extractionVec, 0.0f, 0.0f, 0.0f);
    for (colNo = 0; colNo < numCols; colNo++) {
        sphereNo = pColReport[colNo].sphereNo;
        if (sphereNo != -1 && !(pColReport[colNo].type & 0x80000000)) {
            f = Vec3_Dot(&extractionVec, &pColReport[colNo].dir);
            d = pColReport[colNo].penetration;
            d -= 0.01f;
            d -= f;
            if (d > 0.0f) {
                Vec3_ScaleAdd(&extractionVec, &pColReport[colNo].dir, d);
            }
        }
    }

    f = Vec3_Len(&extractionVec);
    if (f > gBodyCol.maxExtraction) {
        Vec3_Scale(&extractionVec, gBodyCol.maxExtraction / f);
    }
    if (f < gBodyCol.minExtraction) {
        Vec3_Zero(&extractionVec);
    } else {
        Vec3_NormCopy(&dir, &extractionVec);
        Vec3_ScaleAdd(&extractionVec, &dir, -gBodyCol.minExtraction);
    }
    pVehPhys->vBodyColExtractionVec = extractionVec;

    // no more than the vehicle can stand
    f = Vec3_Len(&colForce);
    if (f > maxSaneColForce) {
        Vec3_Scale(&colForce, maxSaneColForce / f);
    }
    f = Vec3_Len(&colTorque);
    if (f > maxSaneColTorque) {
        Vec3_Scale(&colTorque, maxSaneColTorque / f);
    }

    ApplyForceTorque(pVehPhys, &colForce, &colTorque);
}

/*
================
ApplyForceTorque

Shares a force in the world's directions and a torque in the body's among the four point masses at the corners of a vehicle's body
================
*/
static void ApplyForceTorque(sVehiclePhysics *pVehPhys, sVec3 *pWorldForce, sVec3 *pBodyTorque)
{
    sVec3 force[4];
    sVec3 localpos[4];
    sVec3 ydir, fdir, fvec;
    sVec3 netForce;
    sVec3 bodyCentre;
    static int recursed = 0;    // unused in the original as well
    int i;                      // our name

    bodyCentre = pVehPhys->vRobCenterOfMass;    // nothing reads it

    for (i = 0; i < 4; i++) {
        localpos[i] = pVehPhys->wheel[i].vRestBodyPos;
    }

    memset(force, 0, sizeof(force));

    // the torque around x and z: up at one end, down at the other
    for (i = 0; i < 4; i++) {
        force[i].y += pBodyTorque->x / (localpos[i].z * 4.0f);
    }
    for (i = 0; i < 4; i++) {
        force[i].y += -pBodyTorque->z / (localpos[i].x * 4.0f);
    }

    // around y: each corner is pushed along the circle
    Vec3_Set(&ydir, 0.0f, 1.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        Vec3_Cross(&fdir, &ydir, &localpos[i]);
        Vec3_Norm(&fdir);
        Vec3_ScaleAdd(&force[i], &fdir, pBodyTorque->y / (Vec3_LenXZ(&localpos[i]) * 4.0f));
    }

    // add what is missing for the force
    Vec3_Zero(&netForce);
    for (i = 0; i < 4; i++) {
        Vec3_MulMat(&force[i], &force[i], &pVehPhys->Body.mOrientation);
        Vec3_AddEq(&netForce, &force[i]);
    }
    Vec3_Sub(&fvec, pWorldForce, &netForce);
    Vec3_Scale(&fvec, 0.25f);
    for (i = 0; i < 4; i++) {
        Vec3_AddEq(&force[i], &fvec);
    }

    for (i = 0; i < 4; i++) {
        Vec3_AddEq(&pVehPhys->wheel[i].pmBody.vForces, &force[i]);
        Vec3_AddEq(&gDbgFTForces[i], &force[i]);
    }
}

/*
================
CommonKeystrokes

Does nothing in the release
================
*/
bool CommonKeystrokes(u8 key, u8 flags)
{
    return false;
}

/*
================
RPittKeystrokes

Does nothing in the release
================
*/
bool RPittKeystrokes(u8 key, u8 flags)
{
    return false;
}

/*
================
CarPhysicsDebugKeyboard

Offers a key to the functions for debugging. Returns whether one of them took it
================
*/
bool CarPhysicsDebugKeyboard(u8 key, u8 flags)
{
    if (CommonKeystrokes(key, flags)) {
        return true;
    }
    if (SDunnKeystrokes(key, flags)) {
        return true;
    }
    return false;
}
