// terragen.h -- the dunes: how high the ground is at a point

#ifndef TERRAGEN_H
#define TERRAGEN_H

/*
================
TerrGetHeightFloat

The height of the dunes at a point of their grid, whose squares are 4 units wide. The map has 1024 by 1024 points and repeats, and its rows run the
other way than z. A height is the mean of 4 points of the map, or of 9
================
*/
static inline f32 TerrGetHeightFloat(f32 fx, f32 fy)    // our name
{
    s32 xx;
    s32 yy;
    u8 *pD = gLevelVar.pLevelRes->pDuneLevel->pDemData;
    f32 a;

    fy = -fy;
    xx = (s32) fx;
    yy = (s32) fy;
    xx += gDuneOffsetX;
    yy += gDuneOffsetZ;

    if (gTerraVar.smoothFunc) {
        a = *(pD + (xx & 0x3FF) + ((yy & 0x3FF) << 10))
                + *(pD + ((xx + 1) & 0x3FF) + ((yy & 0x3FF) << 10))
                + *(pD + (xx & 0x3FF) + (((yy + 1) & 0x3FF) << 10))
                + *(pD + ((xx + 1) & 0x3FF) + (((yy + 1) & 0x3FF) << 10));
        return a * 0.25f * gTerraVar.yscale;
    }

    a = *(pD + (xx & 0x3FF) + ((yy & 0x3FF) << 10))
            + *(pD + ((xx + 1) & 0x3FF) + ((yy & 0x3FF) << 10))
            + *(pD + ((xx - 1) & 0x3FF) + ((yy & 0x3FF) << 10))
            + *(pD + (xx & 0x3FF) + (((yy + 1) & 0x3FF) << 10))
            + *(pD + ((xx + 1) & 0x3FF) + (((yy + 1) & 0x3FF) << 10))
            + *(pD + ((xx - 1) & 0x3FF) + (((yy + 1) & 0x3FF) << 10))
            + *(pD + (xx & 0x3FF) + (((yy - 1) & 0x3FF) << 10))
            + *(pD + ((xx + 1) & 0x3FF) + (((yy - 1) & 0x3FF) << 10))
            + *(pD + ((xx - 1) & 0x3FF) + (((yy - 1) & 0x3FF) << 10));
    return a * 0.1111111f * gTerraVar.yscale;
}

/*
================
TerrGetHeight

The height of the dunes at a corner of their grid, whose squares are 4 units wide. The map has 1024 by 1024 points and repeats, and its rows run the
other way than z. A height is the mean of 4 points of the map, or of 9
================
*/
static inline f32 TerrGetHeight(s32 xx, s32 yy)    // our name
{
    u8 *pD = gLevelVar.pLevelRes->pDuneLevel->pDemData;
    f32 a;

    xx = xx + gDuneOffsetX;
    yy = -yy;
    yy += gDuneOffsetZ;
    if (gTerraVar.smoothFunc) {
        a = *(pD + (xx & 0x3FF) + ((yy & 0x3FF) << 10)) + *(pD + ((xx + 1) & 0x3FF) + ((yy & 0x3FF) << 10))
                + *(pD + (xx & 0x3FF) + (((yy + 1) & 0x3FF) << 10)) + *(pD + ((xx + 1) & 0x3FF) + (((yy + 1) & 0x3FF) << 10));
        return a * 0.25f * gTerraVar.yscale;
    }
    a = *(pD + (xx & 0x3FF) + ((yy & 0x3FF) << 10)) + *(pD + ((xx + 1) & 0x3FF) + ((yy & 0x3FF) << 10))
            + *(pD + ((xx - 1) & 0x3FF) + ((yy & 0x3FF) << 10)) + *(pD + (xx & 0x3FF) + (((yy + 1) & 0x3FF) << 10))
            + *(pD + ((xx + 1) & 0x3FF) + (((yy + 1) & 0x3FF) << 10)) + *(pD + ((xx - 1) & 0x3FF) + (((yy + 1) & 0x3FF) << 10))
            + *(pD + (xx & 0x3FF) + (((yy - 1) & 0x3FF) << 10)) + *(pD + ((xx + 1) & 0x3FF) + (((yy - 1) & 0x3FF) << 10))
            + *(pD + ((xx - 1) & 0x3FF) + (((yy - 1) & 0x3FF) << 10));
    return a * 0.1111111f * gTerraVar.yscale;
}

/*
================
TerrGetHeightWorld

The height of the ground at a point: on a dune level the point is one of the grid, on the others it is one of the world, and a ray from 50 above finds
the ground
================
*/
static inline f32 TerrGetHeightWorld(f32 xx, f32 yy)    // our name
{
    if (gLevelVar.pLevelRes->pDuneLevel) {
        return TerrGetHeightFloat(xx, yy);
    } else {
        sVec3 pos;

        xx += gDuneOffsetX;
        yy += gDuneOffsetZ;

        pos.x = xx;
        pos.y = 50.0f;
        pos.z = yy;

        return DakColRayCastDown(&pos)->lastHit.y;
    }
}

/*
================
TerrGetTint

The colour of the ground at a corner of the grid of the dunes, from the map of their shadows. That map has 512 by 512 points of 3 bytes, half as
fine as the map of the heights: in between, the colour is mixed from the 4 points around. With a step of 3 or more it is always the mean of 4 points
================
*/
static inline u32 TerrGetTint(s32 xx, s32 yy, s32 step)    // our name
{
    s32 Rc;
    s32 Rc2;
    s32 Rc3;
    s32 Rc4;
    s32 Gc;
    s32 Gc2;
    s32 Gc3;
    s32 Gc4;
    s32 Bc;
    s32 Bc2;
    s32 Bc3;
    s32 Bc4;
    u8 *c;
    u8 *p;

    p = gLevelVar.pLevelRes->pDuneLevel->pShadData;

    xx = xx + gDuneOffsetX;
    yy = -yy;
    yy += gDuneOffsetZ;

    if (step < 3) {
        if ((xx & 1) == 0 && (yy & 1) == 0) {
            xx = xx >> 1;
            yy = yy >> 1;
            Rc = (xx & 0x1FF) * 3 + (yy & 0x1FF) * 512 * 3;
            c = p + Rc;
            Rc = c[0];
            Gc = c[1];
            Bc = c[2];
        } else {
            s32 fx;
            s32 fy;
            s32 fx2;
            s32 fy2;

            fx = xx & 1;
            fy = yy & 1;
            xx = xx >> 1;
            yy = yy >> 1;

            Rc = (xx & 0x1FF) * 3 + (yy & 0x1FF) * 512 * 3;
            c = p + Rc;
            Rc = c[0];
            Gc = c[1];
            Bc = c[2];

            Rc2 = ((xx + 1) & 0x1FF) * 3 + (yy & 0x1FF) * 512 * 3;
            c = p + Rc2;
            Rc2 = c[0];
            Gc2 = c[1];
            Bc2 = c[2];

            Rc3 = (xx & 0x1FF) * 3 + ((yy + 1) & 0x1FF) * 512 * 3;
            c = p + Rc3;
            Rc3 = c[0];
            Gc3 = c[1];
            Bc3 = c[2];

            Rc4 = ((xx + 1) & 0x1FF) * 3 + ((yy + 1) & 0x1FF) * 512 * 3;
            c = p + Rc4;
            Rc4 = c[0];
            Gc4 = c[1];
            Bc4 = c[2];

            // the share of each point, out of 4
            xx = (2 - fx) * (2 - fy);
            yy = fx * (2 - fy);
            fx2 = (2 - fx) * fy;
            fy2 = fx * fy;

            Rc = Rc * xx;
            Rc2 = Rc2 * yy;
            Rc3 = Rc3 * fx2;
            Rc4 = Rc4 * fy2;
            Rc = (Rc + Rc2 + Rc3 + Rc4) >> 2;
            Gc = Gc * xx;
            Gc2 = Gc2 * yy;
            Gc3 = Gc3 * fx2;
            Gc4 = Gc4 * fy2;
            Gc = (Gc + Gc2 + Gc3 + Gc4) >> 2;
            Bc = Bc * xx;
            Bc2 = Bc2 * yy;
            Bc3 = Bc3 * fx2;
            Bc4 = Bc4 * fy2;
            Bc = (Bc + Bc2 + Bc3 + Bc4) >> 2;
        }
    } else {
        xx = xx >> 1;
        yy = yy >> 1;

        Rc = (xx & 0x1FF) * 3 + (yy & 0x1FF) * 512 * 3;
        c = p + Rc;
        Rc = c[0];
        Gc = c[1];
        Bc = c[2];

        Rc2 = ((xx + 1) & 0x1FF) * 3 + (yy & 0x1FF) * 512 * 3;
        c = p + Rc2;
        Rc2 = c[0];
        Gc2 = c[1];
        Bc2 = c[2];

        Rc3 = (xx & 0x1FF) * 3 + ((yy + 1) & 0x1FF) * 512 * 3;
        c = p + Rc3;
        Rc3 = c[0];
        Gc3 = c[1];
        Bc3 = c[2];

        Rc4 = ((xx + 1) & 0x1FF) * 3 + ((yy + 1) & 0x1FF) * 512 * 3;
        c = p + Rc4;
        Rc4 = c[0];
        Gc4 = c[1];
        Bc4 = c[2];

        Rc = (Rc + Rc2 + Rc3 + Rc4) >> 2;
        Gc = (Gc + Gc2 + Gc3 + Gc4) >> 2;
        Bc = (Bc + Bc2 + Bc3 + Bc4) >> 2;
    }

    return Rc + (Gc << 8) + (Bc << 16) + (0xFF << 24);
}

#endif
