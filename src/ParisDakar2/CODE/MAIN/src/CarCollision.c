// CarCollision.c -- keeps the point masses of a vehicle, its wheels, out of the ground

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

sPartSysClass gPSys;
int gpmwcWheelNo;

/*
================
dprintf

Prints a text for debugging and ends the line
================
*/
void dprintf(char *format, ...)
{
    char buffer[255];
    va_list ap;    // our name

    va_start(ap, format);
    strcpy(&buffer[vsprintf(buffer, format, ap)], "\n");
    DebugPrintf(0x40000, "%s", buffer);
}

/*
================
CalcDistanceFromPointToPlane

The distance of a point from the plane that two vectors and a point on it give
================
*/
f32 CalcDistanceFromPointToPlane(sVec3 pt, sVec3 u, sVec3 v, sVec3 ptOnPlane)
{
    sVec3 PQ;
    sVec3 n;

    Vec3_Cross(&n, &u, &v);
    Vec3_Normalise(&n);
    Vec3_Sub(&PQ, &pt, &ptOnPlane);

    return Vec3_Dot(&PQ, &n);
}

/*
================
VehInverseKinetics

Does nothing in the release
================
*/
void VehInverseKinetics(sVehiclePhysics *pV, f32 timeSlice)
{
    // unused in the original as well, all of them: the debug info lists them and the stack frame has room for them
    sVec3 pos;             // unused
    sVec3 realpos;         // unused
    sRigidBody sTempRigidBody;    // unused
    sVec3 v;               // unused
    sVec3 v2;              // unused
    sVec3 v3;              // unused
    sVec3 v4;              // unused
    sVec3 av;              // unused
    sVec3 gridpos;         // unused
    sVec3 Velocity;        // unused
    sVec3 Impulse;         // unused
    sVec3 VelAdd;          // unused
    sVec3 AngVelAdd;       // unused
    sCollision WheelCol;    // unused
    sVec3 vV;              // unused
    sColResHeader TriB1;    // unused
    sColResList TriListB1;    // unused
    sVec3 vVelAdjust;      // unused
    sVec3 vVelBalance;     // unused

    {
        int Timers[3];         // unused
        sColOBB ColBB;         // unused
        sMat33 mRotY;          // unused
        sColRay rCheck;        // unused
        sVec3 rV;              // unused
        sVec3 tV;              // unused
        sVec3 vNormal;         // unused
        sVec3 vVN;             // unused
        sVec3 vVT;             // unused
        f32 fDepths[5];        // unused
        u32 uDepthsID[5];      // unused
        sVec3 vRotRays[5];     // unused
        f32 fDepthCheck[4];    // unused
    }
}

/*
================
CollideVehicles

Does nothing in the release
================
*/
void CollideVehicles(sVehiclePhysics *pV1, sVehiclePhysics *pV2)
{
    // unused in the original as well, all of them: the debug info lists them and the stack frame has room for them
    sVec3 pos;         // unused
    sVec3 Velocity;    // unused
    sVec3 vV;          // unused
    sVec3 n;           // unused
    sVec3 vVel;        // unused
    sColResHeader TriB[2];       // unused
    sColResList TriListB[2];     // unused
}

/*
================
GripUp

Moves a grip towards its new value, at most by a fixed step. With check it falls faster than it rises, without it the other way round
================
*/
void GripUp(f32 *n, f32 *o, bool check)
{
    f32 f, cap1, cap2;

    if (!check) {
        cap1 = 0.008f;
        cap2 = 0.02f;
    } else {
        cap1 = 0.02f;
        cap2 = 0.008f;
    }

    f = *n - *o;
    if (f < 0.0f) {
        f = CapMe(f, cap1);
    } else {
        f = CapMe(f, cap2);
    }
    *o += f;
}

f32 tempGetMeOuttaHere = 1.0f;

/*
================
PointMassWorldCollide

Moves a copy of a point mass by one step and takes it out of the triangles around it. Returns the velocity that the ground took away, and gives the
point mass the ground's normal and material
================
*/
sVec3 PointMassWorldCollide(sPointMass *pPM, f32 timeSlice, sDakColCache *pDCC, u32 uId, sVehiclePhysics *pV)
{
    sColOBB ColBB;
    sVec3 pos;         // unused in the original as well
    sVec3 vR, vN, vT, vV, vFin;
    sVec3 vColNorm;    // unused in the original as well
    sVec3 v3;
    u32 i, iVal;
    f32 fD, f, fDs;
    sPointMass sTemp;
    sVec3 vStartVel;
    sVec3 vVelSize;    // unused in the original as well
    sVec3 vNorm;
    f32 fMassInverse;
    f32 fMax;
    sColSphere cSphere;
    s32 CMat;
    sDakColMaterial *pDCM;
    f32 fRadius;       // our name
    f32 fDot;          // our name

    // one step without the ground
    sTemp = *pPM;
    fMassInverse = 1.0f / sTemp.fMass;
    sTemp.vAcceleration = sTemp.vForces;
    Vec3_Scale(&sTemp.vAcceleration, fMassInverse);
    Vec3_ScaleAdd(&sTemp.vVelocity, &sTemp.vAcceleration, timeSlice);
    Vec3_ScaleAdd(&sTemp.vPosition, &sTemp.vVelocity, timeSlice);

    // the triangles around it
    ColBB.h.x = ColBB.h.y = ColBB.h.z = sTemp.fDimension;
    ColBB.pos = sTemp.vPosition;
    ColBB.axes = sTemp.mOrientation;
    gDakColVar.numTri = 0;
    fDs = 0.0f;
    gpmwcWheelNo = uId;
    DakColGetOBB(&ColBB, pDCC, &sTemp.vVelocity, pV);

    fMax = 2.0f;
    iVal = 0xFFFFFFFF;
    Vec3_Zero(&vNorm);
    vNorm.y = 1.0f;
    vStartVel = sTemp.vVelocity;
    pPM->bContact = false;
    pPM->fCloseContact = 0.0f;
    sTemp.fDimension -= pPM->sMatD.fDepth;
    fRadius = sTemp.fDimension;

    for (i = 0; i < gDakColVar.numTri; i++) {
        Vec3_Sub(&vR, &sTemp.vPosition, &gDakColVar.pColTri[i].v[0]);
        fD = Vec3_Dot(&vR, &gDakColVar.pColTri[i].n);
        if (fD <= sTemp.fDimension + 0.1f) {
            if (fD > sTemp.fDimension) {
                pPM->fCloseContact = fD - sTemp.fDimension;
            }
            vN = gDakColVar.pColTri[i].n;
            vV = sTemp.vVelocity;
            f = Vec3_Dot(&vN, &vV);
            cSphere.pos = sTemp.vPosition;
            cSphere.r = sTemp.fDimension + 0.1f;
            if (Col_TriSphereIntersect((sColTri *) &gDakColVar.pColTri[i], &cSphere)) {
                pPM->bContact = true;
                fDs = fD;
                if (fDs <= sTemp.fDimension) {
                    if (f <= 0.0f) {
                        // take away the part of the velocity that goes into the triangle
                        Vec3_Scale(&vN, f);
                        Vec3_Sub(&vT, &vV, &vN);
                        Vec3_Scale(&vN, 0.0f);
                        if (Vec3_Len(&vN) < 0.5f) {
                            Vec3_Zero(&vN);
                        }
                        Vec3_Sub(&vFin, &vT, &vN);

                        // the triangle that the point mass moves against most counts for the ground
                        v3 = pPM->vVelocity;
                        Vec3_Normalise(&v3);
                        fDot = Vec3_Dot(&v3, &gDakColVar.pColTri[i].n);
                        if (fDot < fMax) {
                            fMax = fDot;
                            iVal = i;
                        }
                        sTemp.vVelocity = vFin;
                    }
                }

                // push it out of ground that isn't steep
                Vec3_Sub(&vR, &pPM->vPosition, &gDakColVar.pColTri[i].v[0]);
                fD = Vec3_Dot(&vR, &gDakColVar.pColTri[i].n);
                if (fD < fRadius && gDakColVar.pColTri[i].n.y > 0.7f) {
                    vR = gDakColVar.pColTri->n;    // BUG: the normal of the first triangle, not of this one
                    Vec3_Scale(&vR, (fRadius - fD) * gDakColVar.pColTri[i].n.y);
                    f = Vec3_Len(&vR);    // nothing reads this length
                    Vec3_AddEq(&sTemp.vVelocity, &vR);
                }
            }
        }
    }

    Vec3_SubEq(&vStartVel, &sTemp.vVelocity);

    if (iVal != 0xFFFFFFFF) {
        CMat = gDakColVar.pColTri[iVal].flags & 0xFF;
        if (gDakColVar.materialOveride != -1) {
            CMat = gDakColVar.materialOveride;
        }
        vNorm = gDakColVar.pColTri[iVal].n;

        pDCM = &gLevelVar.pLevelRes->pDakColMat[CMat];
        pPM->sMatD.fDepth = pDCM->depth;
        pPM->sMatD.fGrip = pDCM->grip;
        pPM->sMatD.fFriction = pDCM->friction;
        pPM->sMatD.CMat = CMat;
        pPM->sMatD.CMatR = CMat >> 2;
        GripUp(&pPM->sMatD.fGrip, &pPM->sMatD.fCurrentGrip, false);
        GripUp(&pPM->sMatD.fFriction, &pPM->sMatD.fCurrentFriction, true);
    }

    pPM->vNorm = vNorm;
    pPM->fGroundHeight = fDs;
    DakColFreeOBB();

    return vStartVel;
}
