// qtn.h -- quaternions

#ifndef QTN_H
#define QTN_H

#include "maths.h"
#include "mathtrig.h"

/*
================
Qtn_SetIdentity

Sets a quaternion to the identity
================
*/
static inline void Qtn_SetIdentity(sQtn *pQtn)    // our name
{
    pQtn->w = 1.0f;
    pQtn->x = 0.0f;
    pQtn->y = 0.0f;
    pQtn->z = 0.0f;
}

/*
================
Qtn_Len

The length of a quaternion
================
*/
static inline f32 Qtn_Len(sQtn *q)    // our name
{
    return Math_Sqrt(q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z);
}

/*
================
Qtn_Normalise

Gives a quaternion the length 1
================
*/
static inline void Qtn_Normalise(sQtn *q)    // our name
{
    f32 len = Qtn_Len(q);

    q->w /= len;
    q->x /= len;
    q->y /= len;
    q->z /= len;
}

/*
================
Qtn_Mult

q = q1 * q2. q may be one of them
================
*/
static inline void Qtn_Mult(sQtn *q, sQtn *q1, sQtn *q2)
{
    register f32 q2x, q2y, q2z, q2w;
    register f32 q1x, q1y, q1z, q1w;

    q2x = q2->x;
    q2y = q2->y;
    q2z = q2->z;
    q2w = q2->w;

    q1x = q1->x;
    q1y = q1->y;
    q1z = q1->z;
    q1w = q1->w;

    q->w = q1w * q2w - q1x * q2x - q1y * q2y - q1z * q2z;
    q->x = q1w * q2x + q1x * q2w + q1y * q2z - q1z * q2y;
    q->y = q1w * q2y + q1y * q2w + q1z * q2x - q1x * q2z;
    q->z = q1w * q2z + q1z * q2w + q1x * q2y - q1y * q2x;
}

/*
================
Qtn_Dot

The dot product
================
*/
static inline f32 Qtn_Dot(sQtn *q1, sQtn *q2)
{
    return q1->x * q2->x + q1->y * q2->y + q1->z * q2->z + q1->w * q2->w;
}

/*
================
Qtn_RotPoint

Turns a point
================
*/
static inline void Qtn_RotPoint(sVec3 *res_p, sVec3 *p, sQtn *q)
{
    sQtn q3;

    q3.w = -(q->x * p->x) - q->y * p->y - q->z * p->z;
    q3.x = q->w * p->x + q->y * p->z - q->z * p->y;
    q3.y = q->w * p->y + q->z * p->x - q->x * p->z;
    q3.z = q->w * p->z + q->x * p->y - q->y * p->x;

    res_p->x = q3.x * q->w - q3.w * q->x - q3.y * q->z + q3.z * q->y;
    res_p->y = q3.y * q->w - q3.w * q->y - q3.z * q->x + q3.x * q->z;
    res_p->z = q3.z * q->w - q3.w * q->z - q3.x * q->y + q3.y * q->x;
}

/*
================
Qtn_Inv

Turns a quaternion of the length 1 into the one that turns back
================
*/
static inline void Qtn_Inv(sQtn *q)    // our name
{
    q->x = -q->x;
    q->y = -q->y;
    q->z = -q->z;
}

/*
================
Qtn_FromMat

The quaternion of a matrix
================
*/
static inline void Qtn_FromMat(sQtn *q, sMat33 *mat_p)
{
    f32 tr, s;
    int i, j, k;
    register f32 (*mat)[3];
    register f32 *qtn;

    mat = (f32 (*)[3]) mat_p;

    // the trace of the matrix
    tr = mat[0][0] + mat[1][1] + mat[2][2];

    if (tr > 0.0f) {
        s = Math_Sqrt(tr + 1.0f);
        q->w = s * 0.5f;
        s = 0.5f / s;

        q->x = (mat[1][2] - mat[2][1]) * s;
        q->y = (mat[2][0] - mat[0][2]) * s;
        q->z = (mat[0][1] - mat[1][0]) * s;
    } else {
        // start from the largest element of the diagonal
        qtn = (f32 *) q;
        i = 0;

        if (mat[1][1] > mat[0][0]) {
            i = 1;
        }
        if (mat[2][2] > mat[i][i]) {
            i = 2;
        }

        j = gaQtnNxt[i];
        k = gaQtnNxt[j];

        s = Math_Sqrt(mat[i][i] - (mat[j][j] + mat[k][k]) + 1.0f);

        qtn[i + 1] = s * 0.5f;
        s = 0.5f / s;

        qtn[0] = (mat[j][k] - mat[k][j]) * s;
        qtn[j + 1] = (mat[i][j] + mat[j][i]) * s;
        qtn[k + 1] = (mat[i][k] + mat[k][i]) * s;
    }
}

/*
================
Qtn_ToMat

The matrix of a quaternion
================
*/
static inline void Qtn_ToMat(sMat33 *mat_p, sQtn *q)
{
    register f32 (*mat)[3];
    f32 x2, y2, z2;
    f32 xx, yy, zz;
    f32 wx, wy, wz;
    f32 xy, yz, xz;

    mat = (f32 (*)[3]) mat_p;

    x2 = q->x + q->x;
    y2 = q->y + q->y;
    z2 = q->z + q->z;

    xx = q->x * x2;
    yy = q->y * y2;
    zz = q->z * z2;
    wx = q->w * x2;
    wy = q->w * y2;
    wz = q->w * z2;
    xy = q->x * y2;
    yz = q->y * z2;
    xz = q->x * z2;

    mat[0][0] = 1.0f - (yy + zz);
    mat[1][1] = 1.0f - (xx + zz);
    mat[2][2] = 1.0f - (xx + yy);

    mat[0][1] = xy + wz;
    mat[1][0] = xy - wz;

    mat[0][2] = xz - wy;
    mat[2][0] = xz + wy;

    mat[1][2] = yz + wx;
    mat[2][1] = yz - wx;
}

/*
================
Qtn_SetRot

The quaternion that turns around an axis. A whole turn is 65536
================
*/
static inline void Qtn_SetRot(sQtn *q, sVec3 *axis_p, s32 ang)    // our name
{
    f32 s;

    ang >>= 1;

    s = Math_Sin(ang);

    q->w = Math_Cos(ang);
    q->x = axis_p->x * s;
    q->y = axis_p->y * s;
    q->z = axis_p->z * s;
}

/*
================
Qtn_ToEuler

The three angles of a quaternion, in radians
================
*/
static inline void Qtn_ToEuler(f32 *xrot, f32 *yrot, f32 *zrot, sQtn *qtn)    // our name
{
    sMat43 mat;
    f32 cy;
    f32 nQ;
    f32 s;
    f32 xs, ys, zs;
    f32 wx, wy, wz;
    f32 xx, xy, xz;
    f32 yy, yz, zz;

    nQ = qtn->x * qtn->x + qtn->y * qtn->y + qtn->z * qtn->z + qtn->w * qtn->w;
    s = nQ > 0.0f ? 2.0f / nQ : 0.0f;
    xs = qtn->x * s;
    ys = qtn->y * s;
    zs = qtn->z * s;

    wx = qtn->w * xs;
    wy = qtn->w * ys;
    wz = qtn->w * zs;

    xx = qtn->x * xs;
    xy = qtn->x * ys;
    xz = qtn->x * zs;

    yy = qtn->y * ys;
    yz = qtn->y * zs;
    zz = qtn->z * zs;

    mat.Xx = 1.0f - (yy + zz);
    mat.Xy = xy - wz;
    mat.Xz = xz + wy;

    mat.Yx = xy + wz;
    mat.Yy = 1.0f - (xx + zz);
    mat.Yz = yz - wx;

    mat.Zx = xz - wy;
    mat.Zy = yz + wx;
    mat.Zz = 1.0f - (xx + yy);

    mat.Wx = 0.0f;
    mat.Wy = 0.0f;
    mat.Wz = 0.0f;

    cy = Math_Sqrt(mat.Xx * mat.Xx + mat.Yx * mat.Yx);
    if (cy > 16.0f * FLT_EPSILON) {
        *xrot = atan2f(mat.Zy, mat.Zz);
        *yrot = atan2f(-mat.Zx, cy);
        *zrot = atan2f(mat.Yx, mat.Xx);
    } else {
        *xrot = atan2f(-mat.Yz, mat.Yy);
        *yrot = atan2f(-mat.Zx, cy);
        *zrot = 0.0f;
    }
}

/*
================
Qtn_Slerp

A quaternion between two, the shorter way round. t is 0 for q1 and 1 for q2
================
*/
static inline void Qtn_Slerp(sQtn *q, sQtn *q1, sQtn *q2, f32 t)
{
    sQtn q2near;
    f32 theta;
    f32 costheta;
    f32 sintheta;
    f32 alpha;
    f32 beta;

    costheta = Qtn_Dot(q1, q2);

    if (costheta < 0.0f) {
        costheta = -costheta;

        q2near.x = -q2->x;
        q2near.y = -q2->y;
        q2near.z = -q2->z;
        q2near.w = -q2->w;
    } else {
        q2near = *q2;
    }

    if (1.0f - costheta > 1e-05f) {
        theta = acosf(costheta);
        sintheta = 1.0f / sinf(theta);

        alpha = sintheta * sinf((1.0f - t) * theta);
        beta = sintheta * sinf(t * theta);
    } else {
        alpha = 1.0f - t;
        beta = t;
    }

    q->x = alpha * q1->x + beta * q2near.x;
    q->y = alpha * q1->y + beta * q2near.y;
    q->z = alpha * q1->z + beta * q2near.z;
    q->w = alpha * q1->w + beta * q2near.w;
}

/*
================
Qtn_Scale

pDst *= s
================
*/
static inline void Qtn_Scale(sQtn *pDst, f32 s)    // our name
{
    pDst->w *= s;
    pDst->x *= s;
    pDst->y *= s;
    pDst->z *= s;
}

/*
================
Qtn_SubEq

pDst -= pQ
================
*/
static inline void Qtn_SubEq(sQtn *pDst, sQtn *pQ)    // our name
{
    pDst->w -= pQ->w;
    pDst->x -= pQ->x;
    pDst->y -= pQ->y;
    pDst->z -= pQ->z;
}

/*
================
Qtn_MulVecTo

pDst = pQ * pV, a vector counting as a quaternion with a w of 0. pDst must not be pQ
================
*/
static inline void Qtn_MulVecTo(sQtn *pDst, sQtn *pQ, sVec3 *pV)    // our name
{
    pDst->w = -(pQ->x * pV->x + pQ->y * pV->y + pQ->z * pV->z);
    pDst->x = pQ->w * pV->x + pQ->y * pV->z - pQ->z * pV->y;
    pDst->y = pQ->w * pV->y + pQ->z * pV->x - pQ->x * pV->z;
    pDst->z = pQ->w * pV->z + pQ->x * pV->y - pQ->y * pV->x;
}

/*
================
Qtn_MulVec

The same. pDst may be pQ
================
*/
static inline void Qtn_MulVec(sQtn *pDst, sQtn *pQ, sVec3 *pV)    // our name
{
    sQtn r;

    r.w = -(pQ->x * pV->x + pQ->y * pV->y + pQ->z * pV->z);
    r.x = pQ->w * pV->x + pQ->y * pV->z - pQ->z * pV->y;
    r.y = pQ->w * pV->y + pQ->z * pV->x - pQ->x * pV->z;
    r.z = pQ->w * pV->z + pQ->x * pV->y - pQ->y * pV->x;

    *pDst = r;
}

/*
================
Qtn_MulCopy

pDst = pQ1 * pQ2. pDst may be one of them
================
*/
static inline void Qtn_MulCopy(sQtn *pDst, sQtn *pQ1, sQtn *pQ2)    // our name
{
    sQtn r;

    r.w = pQ1->w * pQ2->w - pQ1->x * pQ2->x - pQ1->y * pQ2->y - pQ1->z * pQ2->z;
    r.x = pQ1->w * pQ2->x + pQ1->x * pQ2->w + pQ1->y * pQ2->z - pQ1->z * pQ2->y;
    r.y = pQ1->w * pQ2->y + pQ1->y * pQ2->w + pQ1->z * pQ2->x - pQ1->x * pQ2->z;
    r.z = pQ1->w * pQ2->z + pQ1->z * pQ2->w + pQ1->x * pQ2->y - pQ1->y * pQ2->x;

    *pDst = r;
}

/*
================
Qtn_RotVec

Turns a vector
================
*/
static inline void Qtn_RotVec(sVec3 *pDst, sQtn *pQ, sVec3 *pV)    // our name
{
    sQtn t;
    sQtn qinv;
    sVec3 r;

    qinv = *pQ;
    Qtn_MulVec(&t, pQ, pV);
    Qtn_Inv(&qinv);
    Qtn_MulCopy(&t, &t, &qinv);
    r.x = t.x; r.y = t.y; r.z = t.z;

    *pDst = r;
}

/*
================
Qtn_Decompress

Bits 20 to 29 and 10 to 19 are the axis's x and z, bits 0 to 9 the sine of half the angle, all from -1 to 1. Bits 31 and 30 are the signs of y and w
================
*/
static inline void Qtn_Decompress(sQtn *pQ, u32 compVal)    // our name
{
    u32 xi, zi, si;
    f32 x, y, z;
    f32 s, c;
    f32 dsxz;
    u32 neg, neg_c;

    neg = compVal & 0x80000000;
    neg_c = compVal & 0x40000000;

    xi = (compVal >> 20) & 0x3FF;
    zi = (compVal >> 10) & 0x3FF;
    si = compVal & 0x3FF;

    x = xi * (2.0f / 1023.0f) - 1.0f;
    z = zi * (2.0f / 1023.0f) - 1.0f;
    s = si * (2.0f / 1023.0f) - 1.0f;

    dsxz = x * x + z * z;
    if (dsxz > 1.0f) {
        y = 0.0f;
    } else {
        y = sqrtf(1.0f - dsxz);
        if (neg) {
            y = -y;
        }
    }

    c = sqrtf(1.0f - s * s);
    if (neg_c) {
        c = -c;
    }
    pQ->w = c;
    pQ->x = x * s;
    pQ->y = y * s;
    pQ->z = z * s;
}

/*
================
Qtn_FromEuler

The quaternion that turns by three angles in radians
================
*/
static inline void Qtn_FromEuler(sQtn *pQ, f32 roll, f32 pitch, f32 yaw)    // our name
{
    f32 cyaw, cpitch, croll, syaw, spitch, sroll;
    f32 cyawcpitch, syawspitch, cyawspitch, syawcpitch;

    cyaw = cosf(0.5f * yaw);
    cpitch = cosf(0.5f * pitch);
    croll = cosf(0.5f * roll);
    syaw = sinf(0.5f * yaw);
    spitch = sinf(0.5f * pitch);
    sroll = sinf(0.5f * roll);

    cyawcpitch = cyaw * cpitch;
    syawspitch = syaw * spitch;
    cyawspitch = cyaw * spitch;
    syawcpitch = syaw * cpitch;

    pQ->w = cyawcpitch * croll + syawspitch * sroll;
    pQ->x = cyawcpitch * sroll - syawspitch * croll;
    pQ->y = cyawspitch * croll + syawcpitch * sroll;
    pQ->z = syawcpitch * croll - cyawspitch * sroll;
}

#endif
