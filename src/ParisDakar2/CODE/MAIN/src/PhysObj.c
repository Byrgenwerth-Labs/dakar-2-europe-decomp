// PhysObj.c -- the movable objects of the world: what a vehicle hits or loses flies, falls and comes to rest

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/mathtrig.h"
#include "maths/inc/maths.h"
#include "res/inc/res.h"
#include "snd/inc/snd.h"

sPartSysClass gPSys;

s32 TestAngX = 0;
s32 TestAngY = 0;
s32 TestAngZ = 0;

/*
================
PhysObjAnimationMover

Moves every object that was hit by one step: it flies, turns, falls and bounces on the ground until it is slow enough to lie still. An object that
gets into another chunk of the world moves to that chunk's list, and one that lies still leaves the list of moving objects. Bit 0x40 of an object's
flags is set while it moves
================
*/
void PhysObjAnimationMover(void)
{
    sWorldClass *pG = &gWorldVar;
    sVec3 *pPos;
    sVec3 pos;
    s32 i;
    s32 n;
    sMovingObj *pObj;
    sLeafChunk *pCh;
    sMovingChunkObjects *pMovObj;
    sMovingChunkObjects *pMovObj2;
    sDakColTriProp *pColProp;
    sMat33 mat;
    f32 scale;    // our name

    for (i = 0; i < pG->numMovingObj; i++) {
        pObj = &pG->movingObj[i];
        if (pObj->pWorldEntry->flags & 0x40) {
            switch (pObj->pWorldEntry->type) {
            case PD_OBJECT_CHECKPOINT:
                Vec3_Add(&pObj->pWorldEntry->pos, &pObj->pWorldEntry->pos, &pObj->acc);
                Mat33_SetRotXYZ(&mat, pObj->rotAngX, pObj->rotAngY, pObj->rotAngZ);
                Mat33_Mul(&pObj->pWorldEntry->mat, &pObj->pWorldEntry->matCopy, &mat);

                pObj->acc.y -= 0.05f;
                pObj->rotAngX += pObj->rotMovX;
                pObj->rotAngY += pObj->rotMovY;
                pObj->rotAngZ += pObj->rotMovZ;

                if (pObj->acc.y < 0.0f) {
                    pos = pObj->pWorldEntry->pos;
                    pos.y += 1.0f;
                    pColProp = DakColRayCastDown(&pos);
                    if (pColProp->hasHit && pos.y - pColProp->lastHit.y < 1.3f) {
                        pObj->acc.y = -pObj->acc.y * 0.5f;
                        pObj->acc.x *= 0.8f;
                        pObj->acc.z *= 0.8f;
                        if (fabsf(pObj->acc.y) < 0.06f) {
                            scale = Vec3_Len((sVec3 *) &pObj->pWorldEntry->mat.Xx);
                            pObj->pWorldEntry->flags &= ~0x40;
                            Mat33_SetRotXYZ(&pObj->pWorldEntry->mat, 0, pObj->rotAngY, 0);
                            Vec3_Scale((sVec3 *) &pObj->pWorldEntry->mat.Xx, scale);
                            Vec3_Scale((sVec3 *) &pObj->pWorldEntry->mat.Yx, scale);
                            Vec3_Scale((sVec3 *) &pObj->pWorldEntry->mat.Zx, scale);
                            pObj->pWorldEntry->pos = pColProp->lastHit;
                            pObj->pWorldEntry->pos.y += 0.3f;
                        }
                    }
                }
                break;

            case PD_OBJECT_CONE:
                Vec3_Add(&pObj->pWorldEntry->pos, &pObj->pWorldEntry->pos, &pObj->acc);
                Mat33_SetRotXYZ(&mat, pObj->rotAngX, pObj->rotAngY, pObj->rotAngZ);
                Mat33_Mul(&pObj->pWorldEntry->mat, &pObj->pWorldEntry->matCopy, &mat);

                pObj->acc.y -= 0.05f;
                pObj->rotAngX += pObj->rotMovX;
                pObj->rotAngY += pObj->rotMovY;
                pObj->rotAngZ += pObj->rotMovZ;

                if (pObj->acc.y < 0.0f) {
                    pos = pObj->pWorldEntry->pos;
                    pos.y += 1.0f;
                    pColProp = DakColRayCastDown(&pos);
                    if (pColProp->hasHit && pos.y - pColProp->lastHit.y < 1.15f) {
                        pObj->pWorldEntry->pos = pColProp->lastHit;
                        pObj->acc.x *= 0.8f;
                        pObj->acc.z *= 0.8f;
                        pObj->acc.y = -pObj->acc.y * 0.6f;
                        if (fabsf(pObj->acc.y) < 0.2f) {
                            pObj->pWorldEntry->flags &= ~0x40;
                            Mat33_SetRotXYZ(&pObj->pWorldEntry->mat, 19500, pObj->rotAngY, 0);
                            pObj->pWorldEntry->pos.y += 0.15f;
                        }
                    }
                }
                break;

            case PD_OBJECT_REFLECTOR:
                Vec3_Add(&pObj->pWorldEntry->pos, &pObj->pWorldEntry->pos, &pObj->acc);
                Mat33_SetRotXYZ(&mat, pObj->rotAngX, pObj->rotAngY, pObj->rotAngZ);
                Mat33_Mul(&pObj->pWorldEntry->mat, &pObj->pWorldEntry->matCopy, &mat);

                pObj->acc.y -= 0.03f;
                pObj->rotAngX += pObj->rotMovX;
                pObj->rotAngY += pObj->rotMovY;
                pObj->rotAngZ = pObj->rotAngZ * 0.8f;

                if (pObj->acc.y < 0.0f) {
                    pos = pObj->pWorldEntry->pos;
                    pos.y += 1.0f;
                    pColProp = DakColRayCastDown(&pos);
                    if (pColProp->hasHit && pos.y - pColProp->lastHit.y < 1.35f
                        && pObj->rotAngX > 14000 && pObj->rotAngX < 18000 && pObj->rotAngZ < 2048 && pObj->rotAngZ > -2048) {
                        Mat33_SetRotXYZ(&pObj->pWorldEntry->mat, 16384, pObj->rotAngY, 0);
                    }
                    if (pColProp->hasHit && pos.y - pColProp->lastHit.y < 1.15f) {
                        pObj->pWorldEntry->pos = pColProp->lastHit;
                        pObj->acc.x *= 0.7f;
                        pObj->acc.z *= 0.7f;
                        pObj->acc.y = -pObj->acc.y * 0.6f;
                        if (fabsf(pObj->acc.y) < 0.2f && pObj->rotAngY < 1024) {
                            pObj->pWorldEntry->flags &= ~0x40;
                            Mat33_SetRotXYZ(&pObj->pWorldEntry->mat, 16384, pObj->rotAngY, 0);
                            pObj->pWorldEntry->pos.y += 0.15f;
                        }
                    }
                }
                break;

            case PD_OBJECT_CAR_PART:
                Vec3_Add(&pObj->pWorldEntry->pos, &pObj->pWorldEntry->pos, &pObj->acc);
                Mat33_SetRotXYZ(&mat, pObj->rotAngX, pObj->rotAngY, pObj->rotAngZ);
                Mat33_Mul(&pObj->pWorldEntry->mat, &pObj->pWorldEntry->matCopy, &mat);

                pObj->acc.y -= 0.03f;
                pObj->rotAngX += pObj->rotMovX;
                pObj->rotAngY += pObj->rotMovY;
                pObj->rotAngZ += pObj->rotMovZ;

                if (pObj->acc.y < 0.0f) {
                    pos = pObj->pWorldEntry->pos;
                    pos.y += 1.0f;
                    pColProp = DakColRayCastDown(&pos);
                    // BUG: tests how fast it turns, not how it stands, and none turns that fast
                    if (pColProp->hasHit && pos.y - pColProp->lastHit.y < 1.35f
                        && pObj->rotMovX > 14000 && pObj->rotMovX < 18000 && pObj->rotMovZ < 2048 && pObj->rotMovZ > -2048) {
                        Mat33_SetRotXYZ(&pObj->pWorldEntry->mat, 16384, pObj->rotAngY, 0);
                    }
                    if (pColProp->hasHit && pos.y - pColProp->lastHit.y < 1.15f) {
                        pObj->pWorldEntry->pos = pColProp->lastHit;
                        pObj->acc.x *= 0.7f;
                        pObj->acc.z *= 0.7f;
                        pObj->acc.y = -pObj->acc.y * 0.6f;
                        if (fabsf(pObj->acc.y) < 0.1f) {
                            pObj->pWorldEntry->flags &= ~0x40;
                            Mat33_SetRotXYZ(&pObj->pWorldEntry->mat, 16384, pObj->rotAngY, 0);
                            pObj->pWorldEntry->pos.y += 0.15f;
                        }
                    }
                }
                break;
            }

            // which chunk of the world it is in now
            pPos = &pObj->pWorldEntry->pos;
            pCh = pObj->pChunk;
            if (!pG->streamed || ResIsStreamLoaded(&pCh->pXMT)) {
                pMovObj = pCh->pXMT->pMovingObj;
            } else {
                pObj->pChunk = NULL;
                pCh = NULL;
                pObj->pWorldEntry->flags &= ~0x40;
            }

            if (pCh) {
                if (pPos->x < pCh->min.x || pPos->z < pCh->min.z || pPos->x > pCh->max.x || pPos->z > pCh->max.z) {
                    pCh = DakColFindChunk(pPos);
                    if (pCh != pObj->pChunk) {
                        if (pCh) {
                            if (!pG->streamed || ResIsStreamLoaded(&pCh->pXMT)) {
                                for (n = 0; n < pMovObj->numObjects; n++) {
                                    if (pObj->pWorldEntry == pMovObj->aMovingObj[n].pMovEntry) {
                                        pMovObj2 = pCh->pXMT->pMovingObj;
                                        pMovObj2->aMovingObj[pMovObj2->numObjects] = pMovObj->aMovingObj[n];
                                        if (pMovObj->aMovingObj[n].pMovEntry->type == PD_OBJECT_CAR_PART) {
                                            sSkeletonNode *pN = (sSkeletonNode *) pMovObj->aMovingObj[n].pMovEntry->pObj;

                                            // BUG: the part that gets the free place in the old list below isn't told its new index
                                            pN->movObjIdx = pMovObj2->numObjects;
                                            pN->pCh = pCh;
                                        }
                                        pMovObj2->numObjects++;
                                        pObj->pChunk = pCh;
                                        if (n != pMovObj->numObjects - 1) {
                                            pMovObj->aMovingObj[n] = pMovObj->aMovingObj[pMovObj->numObjects - 1];
                                        }
                                        pMovObj->numObjects--;
                                        break;
                                    }
                                }
                            }
                        } else {
                            // it left the world
                            for (n = 0; n < pMovObj->numObjects; n++) {
                                if (pObj->pWorldEntry == pMovObj->aMovingObj[n].pMovEntry) {
                                    if (n != pMovObj->numObjects - 1) {
                                        pMovObj->aMovingObj[n] = pMovObj->aMovingObj[pMovObj->numObjects - 1];
                                        if (pMovObj->aMovingObj[n].pMovEntry->type == PD_OBJECT_CAR_PART) {
                                            sSkeletonNode *pN = (sSkeletonNode *) pMovObj->aMovingObj[n].pMovEntry->pObj;

                                            // BUG: this is the part that got the place, not the one that was taken out
                                            pN->movObjIdx = 0;
                                            pN->pCh = NULL;
                                        }
                                    }
                                    pMovObj->numObjects--;
                                    break;
                                }
                            }
                            pObj->pWorldEntry->flags &= ~0x40;
                        }
                    }
                }
            }
        }

        // one that lies still gives its place to the last one, which isn't moved this time
        if (!(pObj->pWorldEntry->flags & 0x40)) {
            if (i != pG->numMovingObj - 1) {
                pG->movingObj[i] = pG->movingObj[pG->numMovingObj - 1];
            }
            pG->numMovingObj--;
        }
    }
}

/*
================
PhysObjInsertHitObject

An object of the world, or a part that fell off a vehicle, was hit: it flies away with some of the vehicle's velocity, turning by chance, and makes
the sound of its kind. There is room for 32 that move at a time
================
*/
void PhysObjInsertHitObject(sLeafChunk *pChunk, sWorldObjectEntry *pEntry, sVehiclePhysics *pV, s32 type)
{
    sWorldClass *pWG = &gWorldVar;
    s32 o;
    sVec3 v;
    s32 soundToPlay = -1;

    o = pWG->numMovingObj;
    if (o < 32) {
        switch (type) {
        case PD_OBJECT_CHECKPOINT:
            if (gGameVar.gameType == GAME_TYPE_ARCADE) {
                break;
            }
            soundToPlay = 8;
            pEntry->flags |= 0x40;
            pWG->movingObj[o].pWorldEntry = pEntry;
            pWG->movingObj[o].pChunk = pChunk;
            pWG->movingObj[o].mass = 1.0f;
            pWG->movingObj[o].radius = 1.0f;
            Vec3_Set(&pWG->movingObj[o].acc,
                    (RandomGetND2() & 0x3FFF) / 65535.0f - 0.125f,
                    (RandomGetND2() & 0x3FFF) / 65535.0f + 0.1f,
                    (RandomGetND2() & 0x3FFF) / 65535.0f - 0.125f);
            Vec3_ScaleCopy(&v, &pV->Body.vVelocity, 0.02f);
            Vec3_Add(&pWG->movingObj[o].acc, &pWG->movingObj[o].acc, &v);
            pWG->movingObj[o].rotAngX = 0;
            pWG->movingObj[o].rotAngY = 0;
            pWG->movingObj[o].rotAngZ = 0;
            pWG->movingObj[o].rotMovX = (RandomGetND2() & 0x1001) - 2048;
            pWG->movingObj[o].rotMovY = (RandomGetND2() & 0x1001) - 2048;
            pWG->movingObj[o].rotMovZ = (RandomGetND2() & 0x1001) - 2048;
            pWG->numMovingObj++;
            break;

        case PD_OBJECT_CONE:
            soundToPlay = 19;
            pEntry->flags |= 0x40;
            pWG->movingObj[o].pWorldEntry = pEntry;
            pWG->movingObj[o].pChunk = pChunk;
            pWG->movingObj[o].mass = 1.0f;
            pWG->movingObj[o].radius = 1.0f;
            Vec3_Set(&pWG->movingObj[o].acc,
                    (RandomGetND2() & 0x3FFF) / 65535.0f - 0.125f,
                    (RandomGetND2() & 0x3FFF) / 52768.0f + 0.3f,
                    (RandomGetND2() & 0x3FFF) / 65535.0f - 0.125f);
            Vec3_ScaleCopy(&v, &pV->Body.vVelocity, 0.02f);
            Vec3_Add(&pWG->movingObj[o].acc, &pWG->movingObj[o].acc, &v);
            pWG->movingObj[o].rotAngX = 0;
            pWG->movingObj[o].rotAngY = 0;
            pWG->movingObj[o].rotAngZ = 0;
            pWG->movingObj[o].rotMovX = (RandomGetND2() & 0x1FFF) - 4096;
            pWG->movingObj[o].rotMovY = (RandomGetND2() & 0x1FFF) - 4096;
            pWG->movingObj[o].rotMovZ = (RandomGetND2() & 0x1FFF) - 4096;
            pWG->numMovingObj++;
            break;

        case PD_OBJECT_REFLECTOR:
            soundToPlay = 8;
            pEntry->flags |= 0x40;
            pWG->movingObj[o].pWorldEntry = pEntry;
            pWG->movingObj[o].pChunk = pChunk;
            pWG->movingObj[o].mass = 1.0f;
            pWG->movingObj[o].radius = 1.0f;
            Vec3_Set(&pWG->movingObj[o].acc,
                    (RandomGetND2() & 0x3FFF) / 261824.0f - 0.0312f,
                    (RandomGetND2() & 0x3FFF) / 42768.0f + 0.1f,
                    (RandomGetND2() & 0x3FFF) / 261824.0f - 0.0312f);
            Vec3_ScaleCopy(&v, &pV->Body.vVelocity, 0.03f);
            Vec3_Add(&pWG->movingObj[o].acc, &pWG->movingObj[o].acc, &v);
            pWG->movingObj[o].rotAngX = 0;
            pWG->movingObj[o].rotAngY = 0;
            pWG->movingObj[o].rotAngZ = 0;
            pWG->movingObj[o].rotMovX = (RandomGetND2() & 0x3FF) - 512;
            pWG->movingObj[o].rotMovY = (RandomGetND2() & 0x3FF) - 512;
            pWG->movingObj[o].rotMovZ = (RandomGetND2() & 0x3FF) - 512;
            pWG->numMovingObj++;
            break;

        case PD_OBJECT_CAR_PART:
            {
                // the sound depends on the part, and it keeps the vehicle's colour
                sSkeletonNode *pSkelNode = (sSkeletonNode *) pEntry->pObj;

                switch (pSkelNode->tag) {
                case 28:
                case 29:
                    soundToPlay = 6;
                    break;
                case 30:
                case 31:
                    soundToPlay = 11;
                    break;
                case 32:
                    soundToPlay = -1;
                    break;
                default:
                    soundToPlay = 19;
                    break;
                }

                pEntry->flags |= 0x40;
                pEntry->tint = (u8) ((sVehicle *) ((u8 *) pV - (u32) &((sVehicle *) 0)->vehPhysics))->tintR
                        + ((u8) ((sVehicle *) ((u8 *) pV - (u32) &((sVehicle *) 0)->vehPhysics))->tintG << 8)
                        + ((u8) ((sVehicle *) ((u8 *) pV - (u32) &((sVehicle *) 0)->vehPhysics))->tintB << 16);
                pWG->movingObj[o].pWorldEntry = pEntry;
                pWG->movingObj[o].pChunk = pChunk;
                pWG->movingObj[o].mass = 1.0f;
                pWG->movingObj[o].radius = 1.0f;
                Vec3_Set(&pWG->movingObj[o].acc,
                        (RandomGetND2() & 0x3FFF) / 261824.0f - 0.0312f,
                        (RandomGetND2() & 0x3FFF) / 42768.0f + 0.05f,
                        (RandomGetND2() & 0x3FFF) / 261824.0f - 0.0312f);
                Vec3_ScaleCopy(&v, &pV->Body.vVelocity, 0.03f);
                Vec3_Add(&pWG->movingObj[o].acc, &pWG->movingObj[o].acc, &v);
                pWG->movingObj[o].rotAngX = 0;
                pWG->movingObj[o].rotAngY = 0;
                pWG->movingObj[o].rotAngZ = 0;
                pWG->movingObj[o].rotMovX = (RandomGetND2() & 0x3FF) - 512;
                pWG->movingObj[o].rotMovY = (RandomGetND2() & 0x3FF) - 512;
                pWG->movingObj[o].rotMovZ = (RandomGetND2() & 0x3FF) - 512;
                pWG->numMovingObj++;
            }
            break;
        }
    }

    if (soundToPlay != -1) {
        s32 source;
        Snd_3DProps props;

        props.position = pEntry->pos;
        Vec3_Zero(&props.velocity);
        source = SndCreateSource(4, soundToPlay);
        if (source != -1) {
            SndSet3Dprops(source, &props);
            SndPlay(source, 0);
            SndDestroySource(source, SND_DESTROY_AT_END);
        }
    }
}

/*
================
PhysObjFindPhysicsObj

Looks for objects inside a vehicle's box, in the chunks of the world around it: first those that stand where they were put, then those that were moved
before. What it hits flies away, and the first kind goes into the chunk's list of moved objects: bit 0x100 of the flags
================
*/
void PhysObjFindPhysicsObj(sVehiclePhysics *pV)
{
    sWorldClass *pG = &gWorldVar;    // our name
    sVec3 pos;
    sVec3 v1;
    sMat33 mat;    // unused in the original as well
    sChunkObjects *pChObj;
    sMovingChunkObjects *pMovObj;
    sWorldObjectEntry *pWorldEntry;
    sVec3 min;
    sVec3 max;    // unused in the original as well
    s32 i;
    s32 n;
    sXMD *pXMD;

    pos = pV->vBBoxV;
    Vec3_MulMat(&pos, &pos, &pV->Body.mOrientation);
    Vec3_Add(&pos, &pos, &pV->Body.vPosition);

    for (i = 0; i < pV->sDCC.numCache; i++) {
        if (pG->streamed && !ResIsStreamLoaded(&pV->sDCC.pChunkCache[i]->pXMT)) {
            continue;
        }
        pXMD = pV->sDCC.pChunkCache[i]->pXMT->pXMD;
        if (!pXMD) {
            continue;
        }

        pChObj = pV->sDCC.pChunkCache[i]->pXMT->pChObj;
        pMovObj = pV->sDCC.pChunkCache[i]->pXMT->pMovingObj;
        for (n = 0; n < pChObj->numObjects; n++) {
            pWorldEntry = pChObj->pWorldEntry[n];
            if (pWorldEntry->type >= PD_OBJECT_CHECKPOINT && !(pWorldEntry->flags & 0x40) && !(pWorldEntry->flags & 0x100)) {
                Vec3_Sub(&v1, &pWorldEntry->pos, &pos);
                v1.y += 0.2f;
                if (fabsf(Vec3_Dot(&v1, (sVec3 *) &pV->Body.mOrientation.Xx)) > pV->vBBoxH.x) {
                    continue;
                }
                if (fabsf(Vec3_Dot(&v1, (sVec3 *) &pV->Body.mOrientation.Yx)) > pV->vBBoxH.y) {
                    continue;
                }
                if (fabsf(Vec3_Dot(&v1, (sVec3 *) &pV->Body.mOrientation.Zx)) > pV->vBBoxH.z) {
                    continue;
                }
                PhysObjInsertHitObject(pV->sDCC.pChunkCache[i], pWorldEntry, pV, pWorldEntry->type);
                pWorldEntry->flags |= 0x100;
                pMovObj->aMovingObj[pMovObj->numObjects].pMovChunk = pV->sDCC.pChunkCache[i];
                pMovObj->aMovingObj[pMovObj->numObjects].pMovEntry = pWorldEntry;
                pMovObj->numObjects++;
            }
        }

        for (n = 0; n < pMovObj->numObjects; n++) {
            pWorldEntry = pMovObj->aMovingObj[n].pMovEntry;
            if (pWorldEntry->type >= PD_OBJECT_CHECKPOINT && !(pWorldEntry->flags & 0x40)) {
                Vec3_Sub(&v1, &pWorldEntry->pos, &pos);
                v1.y += 0.2f;
                if (fabsf(Vec3_Dot(&v1, (sVec3 *) &pV->Body.mOrientation.Xx)) > pV->vBBoxH.x) {
                    continue;
                }
                if (fabsf(Vec3_Dot(&v1, (sVec3 *) &pV->Body.mOrientation.Yx)) > pV->vBBoxH.y) {
                    continue;
                }
                if (fabsf(Vec3_Dot(&v1, (sVec3 *) &pV->Body.mOrientation.Zx)) > pV->vBBoxH.z) {
                    continue;
                }
                Vec3_Set(&min, 0.0f, 1.3f, 0.0f);    // not used
                PhysObjInsertHitObject(pV->sDCC.pChunkCache[i], pWorldEntry, pV, pWorldEntry->type);
            }
        }
    }
}

/*
================
PhysObjMoverTask

The task for the movable objects: looks what each vehicle hits and moves what flies, and starts itself again after 20 milliseconds
================
*/
void PhysObjMoverTask(void *pData, tTime time)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 i;

    for (i = 0; i < pVehicleVar->vehicleNumActive; i++) {
        PhysObjFindPhysicsObj(&pVehicleVar->Vehicle[i].vehPhysics);
    }

    PhysObjAnimationMover();

    gamePhysObjTask.time = time + 20000;
    TaskCachedInsert(&gamePhysObjTask);
}

/*
================
PhysObjRemove

Takes an object out of a chunk's list of moved objects. The last one of the list gets its place
================
*/
void PhysObjRemove(sLeafChunk *pCh, s32 moveObjIdx)
{
    sWorldClass *pG = &gWorldVar;

    if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
        return;
    }

    if (pCh->pXMT->pMovingObj->numObjects > 1) {
        // BUG: if the last one is a part of a vehicle, its movObjIdx isn't changed
        pCh->pXMT->pMovingObj->aMovingObj[moveObjIdx].pMovChunk =
                pCh->pXMT->pMovingObj->aMovingObj[pCh->pXMT->pMovingObj->numObjects - 1].pMovChunk;
        pCh->pXMT->pMovingObj->aMovingObj[moveObjIdx].pMovEntry =
                pCh->pXMT->pMovingObj->aMovingObj[pCh->pXMT->pMovingObj->numObjects - 1].pMovEntry;
    }
    pCh->pXMT->pMovingObj->numObjects--;
}
