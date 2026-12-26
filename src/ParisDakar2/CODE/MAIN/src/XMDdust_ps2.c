// XMDdust_ps2.c -- the dust on the vehicles: a second model over each part, whose vertices hold the dust's colour and thickness (alpha)

#include "common.h"
#include "vehicle.h"
#include "res/inc/res.h"
#include "maths/inc/vecmat.h"

s32 dustValue = 16;
sPartSysClass gPSys;
sXMDDustClass gXMDDustVar;

/*
================
XMDAlphaReset

Gives all of a vehicle the same dust: a brown one with half of a on the vehicle itself, and half of r, g, b and a on a motorcycle's rider
================
*/
void XMDAlphaReset(sVehicle *pVeh, s32 r, s32 g, s32 b, s32 a)
{
    sXMDDustClass *pG;
    sSkeleton *pSkel;
    u32 j;
    sVec3 xmdCollsionPos;    // unused in the original as well: the debug info and the stack frame have it
    sMat33 world2ModelMat;    // unused as well
    u8 *pRGB;
    s32 lod;
    sSkeletonDetailList **ppDetList;

    pG = &gXMDDustVar;
    pSkel = pVeh->pSkelCurrent;
    if (!pSkel) {
        return;
    }

    r >>= 1;
    g >>= 1;
    b >>= 1;
    a >>= 1;

    pG->r = 80;
    pG->g = 60;
    pG->b = 30;

    if (!(pSkel->flags & SKELETON_FLAGS_NO_UPDATE)) {
        sXMD *pXMD;
        u32 i;
        u32 node;

        for (lod = 0; lod < 4; lod++) {
            ppDetList = VehicleGetLOD(pVeh, lod, 3);
            if (VehicleIsLODLoaded(ppDetList)) {
                for (node = 0; node < pSkel->numNodes; node++) {
                    pXMD = (*ppDetList)->aDetail[node].pXMD;
                    if (pXMD) {
                        for (i = 0; i < pXMD->materials; i++) {
                            pRGB = (u8 *) pXMD->pMaterialList[i]->format.flexible.pRGB;
                            for (j = 0; j < pXMD->pMaterialList[i]->vertices; j++) {
                                *pRGB++ = pG->r;
                                *pRGB++ = pG->g;
                                *pRGB++ = pG->b;
                                *pRGB++ = a;
                            }
                        }
                    }
                }
            }
        }
    }

    if (pVeh->vehType == VEHICLE_TYPE_BIKE) {
        // the place behind the ten sets of models is pBikeData
        ppDetList = VehicleGetLOD(pVeh, 10, 0);
        if (VehicleIsLODLoaded(ppDetList)) {
            s32 s;
            s32 m;
            s32 v;
            sAnimSkin *pSkin;
            sSkinList *pSkinL;
            sAnimSkinMaterial *pSkinMtl;

            pSkinL = pVeh->pVehRes->pBikeData->pRiderRes->pSkins;
            for (s = 0; s < pSkinL->numSkins; s++) {
                pSkin = pSkinL->aSkinC[s].pSkin;
                for (m = 0; m < pSkin->numMaterials; m++) {
                    pSkinMtl = pSkin->pMaterials[m];
                    pRGB = pSkinMtl->pRGB[1];
                    if (pRGB) {
                        for (v = 0; v < pSkinMtl->numVerts; v++) {
                            *pRGB++ = r;
                            *pRGB++ = g;
                            *pRGB++ = b;
                            *pRGB++ = a;
                        }
                    }
                }
            }
        }
    }
}

/*
================
XMDAlphaClean

Takes a away from the dust everywhere on a vehicle and on a motorcycle's rider
================
*/
void XMDAlphaClean(sVehicle *pVeh, s32 a)
{
    sSkeleton *pSkel;
    u32 j;
    sVec3 xmdCollsionPos;    // unused in the original as well: the debug info and the stack frame have it
    sMat33 world2ModelMat;    // unused as well
    u8 *pRGB;
    s32 lod;
    sSkeletonDetailList **ppDetList;
    s32 zot;

    pSkel = pVeh->pSkelCurrent;
    if (!pSkel) {
        return;
    }

    if (!(pSkel->flags & SKELETON_FLAGS_NO_UPDATE)) {
        sXMD *pXMD;
        u32 i;
        u32 node;

        for (lod = 0; lod < 4; lod++) {
            ppDetList = VehicleGetLOD(pVeh, lod, 3);
            if (VehicleIsLODLoaded(ppDetList)) {
                for (node = 0; node < pSkel->numNodes; node++) {
                    pXMD = (*ppDetList)->aDetail[node].pXMD;
                    if (pXMD) {
                        for (i = 0; i < pXMD->materials; i++) {
                            pRGB = (u8 *) pXMD->pMaterialList[i]->format.flexible.pRGB;
                            for (j = 0; j < pXMD->pMaterialList[i]->vertices; j++, pRGB += 4) {
                                zot = pRGB[3];
                                zot -= a;
                                if (zot < 0) {
                                    zot = 0;
                                }
                                pRGB[3] = zot;
                            }
                        }
                    }
                }
            }
        }
    }

    if (pVeh->vehType == VEHICLE_TYPE_BIKE && pVeh->vehicleRider.init) {
        s32 s;
        s32 m;
        s32 v;
        sAnimSkin *pSkin;
        sSkinList *pSkinL;
        sAnimSkinMaterial *pSkinMtl;

        pSkinL = pVeh->pVehRes->pBikeData->pRiderRes->pSkins;
        for (s = 0; s < pSkinL->numSkins; s++) {
            pSkin = pSkinL->aSkinC[s].pSkin;
            for (m = 0; m < pSkin->numMaterials; m++) {
                pSkinMtl = pSkin->pMaterials[m];
                pRGB = pSkinMtl->pRGB[1];
                if (pRGB) {
                    for (v = 0; v < pSkinMtl->numVerts; v++, pRGB += 4) {
                        zot = pRGB[3];
                        zot -= a;
                        if (zot < 0) {
                            zot = 0;
                        }
                        pRGB[3] = zot;
                    }
                }
            }
        }
    }
}

/*
================
XMDDust

Puts dust on the vertices of pXMDTarget inside pSphere, most of it in the middle, and brings its colour nearer to that of the ground.
With gXMDDustVar.dustOrClean set it washes the dust off instead. amount isn't used
================
*/
void XMDDust(sXMD *pXMDTarget, sColSphere *pSphere, f32 amount)
{
    sXMDDustClass *pG;
    u32 i;
    u32 j;
    u8 *pRGB;
    f32 *pXYZ;
    f32 r;
    f32 rad;
    sVec3 pos;
    s32 zot;

    pG = &gXMDDustVar;

    if (!pG->dustOrClean) {
        rad = 16.0f / (pSphere->r * pSphere->r + 1e-9f);
        for (i = 0; i < pXMDTarget->materials; i++) {
            pXYZ = pXMDTarget->pMaterialList[i]->format.flexible.pXYZ;
            if (pXYZ) {
                pRGB = (u8 *) pXMDTarget->pMaterialList[i]->format.flexible.pRGB;
                for (j = 0; j < pXMDTarget->pMaterialList[i]->vertices; j++, pXYZ += 4) {
                    Vec3_Sub(&pos, (sVec3 *) pXYZ, &pSphere->pos);
                    if (XMDDustSphereBoxCheck(pSphere->r, &pos)) {
                        r = 16.0f - (pos.x * pos.x + pos.y * pos.y + pos.z * pos.z) * rad;
                        if (r > 0.0f) {
                            zot = pRGB[3];
                            zot += r;
                            if (zot > 127) {
                                zot = 127;
                            }
                            if (pRGB[0] < pG->r) {
                                pRGB[0] += 4;
                            }
                            if (pRGB[0] > pG->r) {
                                pRGB[0] -= 4;
                            }
                            if (pRGB[1] < pG->g) {
                                pRGB[1] += 4;
                            }
                            if (pRGB[1] > pG->g) {
                                pRGB[1] -= 4;
                            }
                            if (pRGB[2] < pG->b) {
                                pRGB[2] += 4;
                            }
                            if (pRGB[2] > pG->b) {
                                pRGB[2] -= 4;
                            }
                            pRGB[3] = zot;
                        }
                    }
                    pRGB += 4;
                }
            }
        }
    } else {
        rad = 16.0f / (pSphere->r * pSphere->r + 1e-9f);
        for (i = 0; i < pXMDTarget->materials; i++) {
            pXYZ = pXMDTarget->pMaterialList[i]->format.flexible.pXYZ;
            if (pXYZ) {
                pRGB = (u8 *) pXMDTarget->pMaterialList[i]->format.flexible.pRGB;
                for (j = 0; j < pXMDTarget->pMaterialList[i]->vertices; j++, pXYZ += 4) {
                    Vec3_Sub(&pos, (sVec3 *) pXYZ, &pSphere->pos);
                    if (XMDDustSphereBoxCheck(pSphere->r, &pos)) {
                        r = 32.0f - (pos.x * pos.x + pos.y * pos.y + pos.z * pos.z) * rad;
                        if (r > 0.0f) {
                            zot = pRGB[3];
                            zot -= r;
                            if (zot < 0) {
                                zot = 0;
                            }
                            pRGB[3] = zot;
                        }
                    }
                    pRGB += 4;
                }
            }
        }
    }
}

/*
================
XMDDustApply

Puts dust on a vehicle, or washes it off, inside a sphere of the world. Looks for the parts that the sphere touches and turns it into their
coordinates. amount isn't used
================
*/
void XMDDustApply(sVehicle *pVeh, sColSphere *pSphere, f32 amount)
{
    sSkeleton *pSkel;
    sSkeletonNode *pNodes;
    sColSphere xmdSphere;
    sVec3 xmdCollsionPos;
    sColSphere xmdColSphere;
    sMat33 world2ModelMat;
    s32 lod;
    sXMD *pXMD;
    u32 node;
    sSkeletonDetailList **ppDetList;
    sSkeletonNode *pNode;

    pSkel = pVeh->pSkelCurrent;
    if (!pSkel) {
        return;
    }

    pNodes = pSkel->pSkelNodes;

    for (lod = 0; lod < 4; lod++) {
        ppDetList = VehicleGetLOD(pVeh, lod, 3);
        if (VehicleIsLODLoaded(ppDetList) && (*ppDetList)->init) {
            for (node = 0; node < pSkel->numNodes; node++) {
                pNode = &pNodes[node];
                pXMD = (*ppDetList)->aDetail[node].pXMD;
                if (pXMD) {
                    xmdSphere.r = pNode->boundSphereRad;
                    xmdSphere.pos = pNode->spherePos;
                    Vec3_MulMat(&xmdSphere.pos, &pNode->spherePos, &pNode->mat);
                    Vec3_Add(&xmdSphere.pos, &pNode->pos, &xmdSphere.pos);
                    if (Col_SphereIntersect(pSphere, &xmdSphere)) {
                        Vec3_Sub(&xmdCollsionPos, &pSphere->pos, &pNode->pos);
                        Mat33_CopyInverse(&world2ModelMat, &pNode->mat);
                        Vec3_MulMat(&xmdColSphere.pos, &xmdCollsionPos, &world2ModelMat);
                        xmdColSphere.r = pSphere->r;
                        XMDDust(pXMD, &xmdColSphere, 1.0f);
                    }
                }
            }
        }
    }

    if (pVeh->vehType == VEHICLE_TYPE_BIKE && pVeh->vehicleRider.init) {
        sAnimData *pAD;
        s32 skin;
        sXMD *pXMD;

        pAD = pVeh->pVehRes->pBikeData->pRiderRes;
        for (skin = 0; skin < pAD->pSkins->numSkins; skin++) {
            pXMD = pVeh->vehicleRider.apSkinXMD[skin * 2 + 1];
            if (pXMD) {
                XMDDust(pXMD, pSphere, 1.0f);
            }
        }
    }
}

/*
================
GetASphere

The place that lies offset in front of the camera
================
*/
void GetASphere(sVec3 *pos, f32 offset)
{
    sCamera *pCam;

    pCam = gCameraVar.pCamera;
    pos->x = pCam->pos.x + offset * pCam->mat.Zx;
    pos->y = pCam->pos.y + offset * pCam->mat.Zy;
    pos->z = pCam->pos.z + offset * pCam->mat.Zz;
}

/*
================
XMDDustSphereBoxCheck

Whether pPos lies in a cube around the origin that reaches radiusP in each direction
================
*/
s32 XMDDustSphereBoxCheck(f32 radiusP, sVec3 *pPos)
{
    f32 radiusM = -radiusP;

    if (pPos->x > radiusP) {
        return 0;
    }
    if (pPos->y > radiusP) {
        return 0;
    }
    if (pPos->z > radiusP) {
        return 0;
    }
    if (pPos->x < radiusM) {
        return 0;
    }
    if (pPos->y < radiusM) {
        return 0;
    }
    if (pPos->z < radiusM) {
        return 0;
    }
    return 1;
}

/*
================
XMDDustDustWheels

Lets one wheel, taken at random, throw dust in the colour of its ground at the vehicle. In shallow water it washes the dust off instead.
Hard ground gives dust only once in four times, a slow vehicle gets none, and one that stands isn't washed
================
*/
void XMDDustDustWheels(sVehicle *pVeh)
{
    sXMDDustClass *pG;
    s32 i;
    f32 x;
    f32 y;
    f32 z;
    f32 s;
    sColSphere sphere;

    pG = &gXMDDustVar;
    sphere.r = 0.5f;
    s = pVeh->vehPhysics.Body.fSpeed;

    i = RandomGetND2() & (pVeh->vehPhysics.noOfWheels - 1);
    pG->r = gLevelVar.pLevelRes->pDakColMat[pVeh->vehPhysics.wheel[i].MaterialType].r;
    pG->g = gLevelVar.pLevelRes->pDakColMat[pVeh->vehPhysics.wheel[i].MaterialType].g;
    pG->b = gLevelVar.pLevelRes->pDakColMat[pVeh->vehPhysics.wheel[i].MaterialType].b;

    if (RandomGetND2() & 3) {
        if (pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_TARMAC_DRY
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_TARMAC_BROKENUP
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_CONCRETE_DRY
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_CONCRETE_BROKEN
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_COBBLE_DRY
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_BRIDGE_DRY
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_COBBLE_WET
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_BRIDGE_WET
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_TARMAC_WET
                || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_TARMAC_WATERY) {
            return;
        }
    }

    if (pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_CONCRETE_SUBMERGED
            || pVeh->vehPhysics.wheel[i].MaterialType == COLMAT_COBBLE_WATERY) {
        pG->dustOrClean = 1;
        if (s < 1.0f) {
            return;
        }
    } else {
        pG->dustOrClean = 0;
        if (s < 14.0f) {
            return;
        }
    }

    // BUG: this is the wheel of gVehicleVar.pVehicle, always the first vehicle. The others get dust, or lose it, only where they touch that sphere
    VehicleGetWheelPos(i, &sphere.pos);
    if (pVeh->vehType == VEHICLE_TYPE_TRUCK) {
        x = ((f32) (RandomGetND2() & 0x3FF) - 712.0f) / 300.0f;
        y = (f32) (RandomGetND2() & 0x3FF) / 400.0f;
        z = ((f32) (RandomGetND2() & 0x3FF) - 712.0f) / 300.0f;
    } else if (pVeh->vehType == VEHICLE_TYPE_BIKE) {
        x = ((f32) (RandomGetND2() & 0x3FF) - 712.0f) / 300.0f;
        y = (f32) (RandomGetND2() & 0x3FF) / 700.0f;
        z = ((f32) (RandomGetND2() & 0x3FF) - 712.0f) / 300.0f;
    } else {
        x = ((f32) (RandomGetND2() & 0x3FF) - 712.0f) / 500.0f;
        y = (f32) (RandomGetND2() & 0x3FF) / 800.0f;
        z = ((f32) (RandomGetND2() & 0x3FF) - 712.0f) / 500.0f;
    }

    sphere.pos.x += x;
    sphere.pos.y += y;
    sphere.pos.z += z;

    XMDDustApply(pVeh, &sphere, 2.0f);
}

/*
================
XMDDustInit

Lets the dust's models share the places, texture coordinates and normals of the vehicle's own models
================
*/
void XMDDustInit(sVehicle *pVehicle, sSkeletonDetailList **ppDLDust, sSkeletonDetailList **ppDLBase)
{
    s32 node;
    s32 mtl;
    sXMD *pGeo;
    sXMD *pDust;
    sXMDMat *pMtlGeo;
    sXMDMat *pMtlDust;
    sSkeleton *pSkeleton;

    pSkeleton = pVehicle->pSkelCurrent;
    if (!VehicleIsLODLoaded(ppDLBase) || !VehicleIsLODLoaded(ppDLDust)) {
        return;
    }

    for (node = 0; node < pSkeleton->numNodes; node++) {
        pGeo = (*ppDLBase)->aDetail[node].pXMD;
        pDust = (*ppDLDust)->aDetail[node].pXMD;
        if (pGeo && pDust) {
            for (mtl = 0; mtl < pGeo->materials; mtl++) {
                pMtlDust = pDust->pMaterialList[mtl];
                pMtlGeo = pGeo->pMaterialList[mtl];
                pMtlDust->format.flexible.pNorm = pMtlGeo->format.flexible.pNorm;
                pMtlDust->format.flexible.pUV[0] = pMtlGeo->format.flexible.pUV[0];
                pMtlDust->format.flexible.pUV[1] = pMtlGeo->format.flexible.pUV[1];
                pMtlDust->format.flexible.pUV[2] = pMtlGeo->format.flexible.pUV[2];
                pMtlDust->format.flexible.pUV[3] = pMtlGeo->format.flexible.pUV[3];
                pMtlDust->format.flexible.pXYZ = pMtlGeo->format.flexible.pXYZ;
            }
        }
    }
}
