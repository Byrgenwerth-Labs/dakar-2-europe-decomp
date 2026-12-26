// PhysicsBody.c -- rigid bodies made of spheres: forces, movement and collisions with the world

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

sPhysicsVars gPhysicsBodyVar;

static void PhysicsBodyForces(sPhysicsBody *pBody);
static void PhysicsBodyUpdate(sPhysicsBody *pBody, float dt);
static void PhysicsBodyCollision(sPhysicsBody *pBody, float dt, bool tick0);

/*
================
Mat33_BasisX

The X axis of a matrix, its first row
================
*/
static inline sVec3 *Mat33_BasisX(sMat33 *pMat)    // our name
{
    return (sVec3 *) &pMat->Xx;
}

/*
================
Mat33_BasisY

The Y axis of a matrix, its second row
================
*/
static inline sVec3 *Mat33_BasisY(sMat33 *pMat)    // our name
{
    return (sVec3 *) &pMat->Yx;
}

/*
================
Mat33_BasisZ

The Z axis of a matrix, its third row
================
*/
static inline sVec3 *Mat33_BasisZ(sMat33 *pMat)    // our name
{
    return (sVec3 *) &pMat->Zx;
}

/*
================
PhysicsBodyInit

Clears the physics body system and sets its default simulation and collision constants
================
*/
void PhysicsBodyInit(void)
{
    memset(&gPhysicsBodyVar, 0, sizeof(sPhysicsVars));

    gPhysicsBodyVar.bInited = true;
    gPhysicsBodyVar.numBodies = 0;
    gPhysicsBodyVar.impulseFudge = 0.5f;
    gPhysicsBodyVar.frictionFudge = 10.0f;
    gPhysicsBodyVar.gravityStrength = 20.0f;
    gPhysicsBodyVar.maxColPenetration = 0.2f;
    gPhysicsBodyVar.colRepulsionConst = 50.0f;
    gPhysicsBodyVar.colCoEfRest = 0.001f;
    gPhysicsBodyVar.staticThresholdVel = 0.1f;
    gPhysicsBodyVar.staticFricCoef = 0.7f;
    gPhysicsBodyVar.kineticFricCoef = 0.3f;
    gPhysicsBodyVar.linDampConstant = 0.5f;
    gPhysicsBodyVar.angDampConstant = 0.3f;
    gPhysicsBodyVar.minExtraction = 0.1f;
    gPhysicsBodyVar.maxExtraction = 0.5f;
}

/*
================
PhysicsBodyTerm

Deletes all active physics bodies and clears the physics body system
================
*/
void PhysicsBodyTerm(void)
{
    int bodyNo;

    for (bodyNo = 0; bodyNo < 4; bodyNo++) {
        if (gPhysicsBodyVar.pBodyList[bodyNo]) {
            PhysicsBodyDelete(gPhysicsBodyVar.pBodyList[bodyNo]);
        }
    }

    memset(&gPhysicsBodyVar, 0, sizeof(sPhysicsVars));
}

/*
================
PhysicsBodyCreate

Allocates and registers a physics body with room for numSpheres spheres and its collision reports,
setting default mass, inertia and identity orientation. Returns NULL if all four body slots are full
================
*/
sPhysicsBody *PhysicsBodyCreate(int numSpheres)
{
    sPhysicsBody *pBody;
    int bodyNo;
    int size;
    int maxCols;

    for (bodyNo = 0; bodyNo < 4; bodyNo++) {
        if (!gPhysicsBodyVar.pBodyList[bodyNo]) {
            break;
        }
    }

    if (bodyNo == 4) {
        return NULL;
    }

    if (numSpheres < 5) {
        maxCols = numSpheres * 4 + 4;
    } else if (numSpheres < 10) {
        maxCols = numSpheres * 2 + 12;
    } else {
        maxCols = numSpheres + 21;
    }

    size = sizeof(sPhysicsBody) + numSpheres * sizeof(sDakColSphere) + maxCols * sizeof(sDakColSphereReport);
    pBody = NULL;
    MemBlockAllocLo((memHandle *) &pBody, size);

    memset(pBody, 0, size);
    pBody->numSpheres = numSpheres;
    pBody->pSphereList = (sDakColSphere *) (pBody + 1);
    pBody->maxCols = maxCols;
    pBody->pColReport = (sDakColSphereReport *) (pBody->pSphereList + numSpheres);
    pBody->primaryCollision = -1;

    Mat33_SetIdentity(&pBody->mat);
    pBody->mass = 100.0f;
    Vec3_Set(&pBody->inertia, 20.0f, 20.0f, 20.0f);

    gPhysicsBodyVar.pBodyList[bodyNo] = pBody;
    gPhysicsBodyVar.numBodies++;

    return pBody;
}

/*
================
PhysicsBodyDelete

Unregisters and frees a physics body. Returns false if pBody is not in the active list
================
*/
bool PhysicsBodyDelete(sPhysicsBody *pBody)
{
    int bodyNo;

    for (bodyNo = 0; bodyNo < 4; bodyNo++) {
        if (gPhysicsBodyVar.pBodyList[bodyNo] == pBody) {
            break;
        }
    }

    if (bodyNo == 4) {
        return false;
    }

    gPhysicsBodyVar.pBodyList[bodyNo] = NULL;
    gPhysicsBodyVar.numBodies--;
    MemBlockFree((memHandle *) &pBody);

    return true;
}

/*
================
PhysicsBodySimulate

Steps all enabled physics bodies forward by dt seconds: applies forces and integrates motion for
every body, then resolves collisions for every body
================
*/
void PhysicsBodySimulate(float dt)
{
    sPhysicsBody *pBody;
    int bodyNo;

    for (bodyNo = 0; bodyNo < 4; bodyNo++) {
        pBody = gPhysicsBodyVar.pBodyList[bodyNo];
        if (pBody && pBody->enabled) {
            PhysicsBodyForces(pBody);
            PhysicsBodyUpdate(pBody, dt);
        }
    }

    for (bodyNo = 0; bodyNo < 4; bodyNo++) {
        pBody = gPhysicsBodyVar.pBodyList[bodyNo];
        if (pBody && pBody->enabled) {
            PhysicsBodyCollision(pBody, dt, true);
        }
    }
}

/*
================
PhysicsBodyForces

Accumulates gravity, linear damping force and angular damping torque onto pBody
================
*/
static void PhysicsBodyForces(sPhysicsBody *pBody)
{
    sVec3 force;
    sVec3 torque;
    sVec3 angDamp;

    Vec3_Set(&force, 0.0f, -pBody->mass * gPhysicsBodyVar.gravityStrength, 0.0f);
    Vec3_AddEq(&pBody->force, &force);

    Vec3_ScaleCopy(&force, &pBody->vel, -gPhysicsBodyVar.linDampConstant * pBody->mass);
    Vec3_AddEq(&pBody->force, &force);

    Vec3_ScaleCopy(&angDamp, &pBody->inertia, -gPhysicsBodyVar.angDampConstant);
    Vec3_Mul(&torque, &pBody->angVel, &angDamp);
    Vec3_AddEq(&pBody->torque, &torque);
}

/*
================
PhysicsBodyUpdate

Moves and turns a body by one time step with the forces that it has gathered, and sets them to 0
================
*/
static void PhysicsBodyUpdate(sPhysicsBody *pBody, float dt)
{
    sVec3 dv, dx;
    sVec3 wdt, dw;
    sVec3 invInertia;
    sMat33 mat, dR;

    Vec3_ScaleCopy(&pBody->acc, &pBody->force, 1.0f / pBody->mass);
    Vec3_ScaleCopy(&dv, &pBody->acc, dt);
    Vec3_AddEq(&pBody->vel, &dv);
    Vec3_ScaleCopy(&dx, &pBody->vel, dt);
    Vec3_AddEq(&pBody->pos, &dx);

    Vec3_Set(&invInertia, 1.0f / pBody->inertia.x, 1.0f / pBody->inertia.y, 1.0f / pBody->inertia.z);
    Vec3_Mul(&pBody->angAcc, &pBody->torque, &invInertia);
    Vec3_ScaleCopy(&dw, &pBody->angAcc, dt);
    Vec3_AddEq(&pBody->angVel, &dw);

    // turn the matrix by the small angle, then make its axes unit vectors at right angles again
    Vec3_ScaleCopy(&wdt, &pBody->angVel, dt);
    Mat33_Set(&mat, 0.0f, -wdt.z, wdt.y, wdt.z, 0.0f, -wdt.x, -wdt.y, wdt.x, 0.0f);
    Mat33_Mul(&dR, &mat, &pBody->mat);
    Mat33_AddEq(&pBody->mat, &dR);
    Vec3_Norm(Mat33_BasisY(&pBody->mat));
    Vec3_Norm(Mat33_BasisZ(&pBody->mat));
    Vec3_Cross(Mat33_BasisX(&pBody->mat), Mat33_BasisZ(&pBody->mat), Mat33_BasisY(&pBody->mat));
    Vec3_Cross(Mat33_BasisY(&pBody->mat), Mat33_BasisX(&pBody->mat), Mat33_BasisZ(&pBody->mat));

    Vec3_Set(&pBody->force, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pBody->torque, 0.0f, 0.0f, 0.0f);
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

The number of the collision in which the body moves fastest against what it hits, or -1 when it moves away from all of them
================
*/
static int FindPrimaryCollision(sPhysicsBody *pBody)
{
    float fastestCol, f;
    int colNo, sphereNo;
    int fastestColNo, numCols;
    sVec3 dir, localpos, vel;
    sDakColSphereReport *pColReport;
    sDakColSphere *pSphereList;

    pSphereList = pBody->pSphereList;
    pColReport = pBody->pColReport;
    numCols = pBody->numCols;

    fastestColNo = -1;
    fastestCol = 0.0f;
    for (colNo = 0; colNo < numCols; colNo++) {
        sphereNo = pColReport[colNo].sphereNo;
        if (sphereNo != -1) {
            // the point of contact in the body's own space, and how fast it moves
            Vec3_MulMatTransp(&dir, &pColReport[colNo].dir, &pBody->mat);
            Vec3_ScaleCopy(&localpos, &dir, -(pSphereList[sphereNo].r - pColReport[colNo].penetration));
            Vec3_AddEq(&localpos, &pSphereList[sphereNo].pos);
            Vec3_Cross(&vel, &pBody->angVel, &localpos);
            Vec3_MulMat(&vel, &vel, &pBody->mat);
            Vec3_AddEq(&vel, &pBody->vel);

            f = -Vec3_Dot(&vel, &pColReport[colNo].dir);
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
PhysicsBodyCollision

Finds what a body's spheres touch, and adds the forces and torques for the next time step: an impulse for the fastest collision, and for each sphere a
force out of the ground and friction. Then moves the body out of what it is in
================
*/
static void PhysicsBodyCollision(sPhysicsBody *pBody, float dt, bool tick0)
{
    int colNo, sphereNo;
    float f, d;
    float impMag;
    sVec3 dir, vel, localpos;
    sVec3 force, torque;
    float len;      // our name
    float speed;    // our name

    pBody->numCols = DakCollideSphereList(pBody->pVP, pBody->pSphereList, pBody->numSpheres, &pBody->pos,
            &pBody->mat, pBody->pColReport, pBody->maxCols);
    pBody->numSphereContacts = CombineSphereColReports(pBody->numCols, pBody->pColReport);
    pBody->primaryCollision = FindPrimaryCollision(pBody);

    if (pBody->primaryCollision >= 0) {
        colNo = pBody->primaryCollision;
        sphereNo = pBody->pColReport[colNo].sphereNo;

        // the point of contact in the body's own space, and how fast it moves
        Vec3_MulMatTransp(&dir, &pBody->pColReport[colNo].dir, &pBody->mat);
        Vec3_ScaleCopy(&localpos, &dir, -(pBody->pSphereList[sphereNo].r - pBody->pColReport[colNo].penetration));
        Vec3_AddEq(&localpos, &pBody->pSphereList[sphereNo].pos);
        Vec3_Cross(&vel, &pBody->angVel, &localpos);
        Vec3_MulMat(&vel, &vel, &pBody->mat);
        Vec3_AddEq(&vel, &pBody->vel);
        f = -Vec3_Dot(&vel, &pBody->pColReport[colNo].dir);

        impMag = (1.0f + gPhysicsBodyVar.colCoEfRest) * f * pBody->mass / dt;
        Vec3_ScaleCopy(&force, &pBody->pColReport[colNo].dir, impMag * gPhysicsBodyVar.impulseFudge);
        Vec3_AddEq(&pBody->force, &force);
        pBody->colForce = force;
        pBody->colForcePos = localpos;

        Vec3_MulMatTransp(&force, &force, &pBody->mat);
        Vec3_Cross(&torque, &localpos, &force);
        Vec3_AddEq(&pBody->torque, &torque);
    }

    Vec3_Set(&pBody->contactForce, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pBody->frictionForce, 0.0f, 0.0f, 0.0f);

    for (colNo = 0; colNo < pBody->numCols; colNo++) {
        sphereNo = pBody->pColReport[colNo].sphereNo;
        if (sphereNo != -1) {
            // the deeper it is in, the more it is pushed out
            d = pBody->pColReport[colNo].penetration;
            if (d > gPhysicsBodyVar.maxColPenetration) {
                d = gPhysicsBodyVar.maxColPenetration;
            }
            f = d * gPhysicsBodyVar.colRepulsionConst * pBody->mass / pBody->numSphereContacts;
            Vec3_ScaleCopy(&force, &pBody->pColReport[colNo].dir, f);
            Vec3_AddEq(&pBody->contactForce, &force);
            Vec3_AddEq(&pBody->force, &force);

            Vec3_MulMatTransp(&dir, &pBody->pColReport[colNo].dir, &pBody->mat);
            Vec3_ScaleCopy(&localpos, &dir, -(pBody->pSphereList[sphereNo].r - pBody->pColReport[colNo].penetration));
            Vec3_AddEq(&localpos, &pBody->pSphereList[sphereNo].pos);
            Vec3_MulMatTransp(&torque, &force, &pBody->mat);
            Vec3_Cross(&torque, &localpos, &torque);
            Vec3_AddEq(&pBody->torque, &torque);

            Vec3_Cross(&vel, &pBody->angVel, &localpos);
            Vec3_MulMat(&vel, &vel, &pBody->mat);
            Vec3_AddEq(&vel, &pBody->vel);
            d = -Vec3_Dot(&vel, &pBody->pColReport[colNo].dir);
            if (d > 0.0f) {
                // friction against the velocity along the surface
                Vec3_ScaleAdd(&vel, &pBody->pColReport[colNo].dir, d);
                speed = Vec3_Len(&vel);
                if (speed < gPhysicsBodyVar.staticThresholdVel) {
                    f = speed * gPhysicsBodyVar.staticFricCoef * f / gPhysicsBodyVar.staticThresholdVel;
                } else {
                    f = f * gPhysicsBodyVar.kineticFricCoef;
                }
                Vec3_ScaleCopy(&force, &vel, -f * gPhysicsBodyVar.frictionFudge);
                Vec3_AddEq(&pBody->frictionForce, &force);
                Vec3_AddEq(&pBody->force, &force);
                Vec3_MulMatTransp(&torque, &force, &pBody->mat);
                Vec3_Cross(&torque, &localpos, &torque);
                Vec3_AddEq(&pBody->torque, &torque);
            }
        }
    }

    // the shortest way out of everything
    Vec3_Set(&pBody->extractionVec, 0.0f, 0.0f, 0.0f);
    for (colNo = 0; colNo < pBody->numCols; colNo++) {
        sphereNo = pBody->pColReport[colNo].sphereNo;
        if (sphereNo != -1) {
            f = Vec3_Dot(&pBody->extractionVec, &pBody->pColReport[colNo].dir);
            d = pBody->pColReport[colNo].penetration;
            d -= 0.01f;
            d -= f;
            if (d > 0.0f) {
                Vec3_ScaleAdd(&pBody->extractionVec, &pBody->pColReport[colNo].dir, d);
            }
        }
    }

    len = Vec3_Len(&pBody->extractionVec);
    if (len > gPhysicsBodyVar.maxExtraction) {
        Vec3_Scale(&pBody->extractionVec, gPhysicsBodyVar.maxExtraction / len);
    }
    if (len < gPhysicsBodyVar.minExtraction) {
        Vec3_Zero(&pBody->extractionVec);
    } else {
        Vec3_NormCopy(&dir, &pBody->extractionVec);
        Vec3_ScaleAdd(&pBody->extractionVec, &dir, -gPhysicsBodyVar.minExtraction);
    }
    Vec3_AddEq(&pBody->pos, &pBody->extractionVec);
}
