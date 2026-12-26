// camera.h -- what the cameras offer to other files

#ifndef CAMERA_H
#define CAMERA_H

/*
================
CameraCullOBBParts

Whether a box is in a camera's view: inside, outside, or so far over the edge that it reaches out of the larger frustum too and must be clipped
================
*/
static inline eCullResult CameraCullOBBParts(sCamera *pCamera, sVec3 *pOBB_pos, sMat33 *pOBB_axes, sVec3 *pOBB_h)    // our name
{
    eFrustumColResult colRes;
    sColFrustum *pFrust_Guard = &pCamera->guardFrust;

    colRes = Col_FrustumOBBPartsIntersectFuzzy(&pCamera->viewFrust, pOBB_pos, pOBB_axes, pOBB_h);

    if (colRes == FRUS_COL_INSIDE) {
        return CAMERA_CULL_INSIDE;
    } else if (colRes == FRUS_COL_OUTSIDE) {
        return CAMERA_CULL_OUTSIDE;
    } else {
        colRes = Col_FrustumOBBPartsIntersectFuzzy(pFrust_Guard, pOBB_pos, pOBB_axes, pOBB_h);

        if (colRes == FRUS_COL_INSIDE) {
            return CAMERA_CULL_INSIDE;
        }
    }

    return CAMERA_CULL_CULL;
}

/*
================
CameraCullSphere

The same for a sphere
================
*/
static inline eCullResult CameraCullSphere(sCamera *pCamera, sColSphere *pSphere)    // our name
{
    eFrustumColResult colRes;
    sColFrustum *pFrust_Guard = &pCamera->guardFrust;

    colRes = Col_FrustumSphereIntersectFuzzy(&pCamera->viewFrust, pSphere);

    if (colRes == FRUS_COL_INSIDE) {
        return CAMERA_CULL_INSIDE;
    } else if (colRes == FRUS_COL_OUTSIDE) {
        return CAMERA_CULL_OUTSIDE;
    } else {
        colRes = Col_FrustumSphereIntersectFuzzy(pFrust_Guard, pSphere);

        if (colRes == FRUS_COL_INSIDE) {
            return CAMERA_CULL_INSIDE;
        }
    }

    return CAMERA_CULL_CULL;
}

/*
================
CameraFaceY

A matrix that turns a flat thing round the vertical axis until it faces a point
================
*/
static inline void CameraFaceY(sMat33 *pMat, sVec3 *pPos, sVec3 *pTarget)    // our name
{
    sVec3 ts;
    f32 sn;
    f32 cs;
    f32 h;

    Vec3_Sub(&ts, pTarget, pPos);
    h = Math_Sqrt(ts.x * ts.x + ts.z * ts.z);

    h = 1.0f / h;
    sn = ts.x * h;
    cs = ts.z * h;

    Mat33_SetIdentity(pMat);
    pMat->Xx = cs;
    pMat->Zz = cs;
    pMat->Zx = sn;
    pMat->Xz = -sn;
}

#endif
