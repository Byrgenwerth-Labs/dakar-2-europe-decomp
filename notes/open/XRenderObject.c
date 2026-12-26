// XRenderObject (Libraries/X/src/xrender_ps2.c, 0x0018DF50, 6444 bytes): 22 of 1611 instructions differ, all of them the order of the same instructions at the end of XRenderSetupPass
//
// OPEN: every instruction, stack slot and recorded local is right; only the order at the ends of two copies of XRenderSetupPass isn't: e40 to e60 (three copies share it) and 1050 to 1084 (the pass without a texture).
//     original: lui v0,0x5000; or v0,t7,v0; and v1,s0,v1; li a1,48; sw v1,4(a0); sw v0,12(a0); sb a1,3(a0); li a3,16; sb zero,2(a0)
//     here:     lui v0,0x5000; and v1,s0,v1; or v0,t7,v0; li a1,48; sw v1,4(a0); sw v0,12(a0); li a3,16; sb a1,3(a0); lui a4,0x1100; sb zero,2(a0)
// XGRA's XRenderObject is open for the same reason (13 of 1881, about 68 forms tried there, see its notes/open).
// What the records and the compiler's own listing of its scheduler show: one more instruction stood in front of `ori v1,v1,0xffff`, took a place, and is gone in the end, so it copied the packet's pointer to its own register.
// It stood behind the label where the test of texflush ends and in front of everything of the call XDMAAddRefDirect: the original has a record of line 289 there and none of the call (292) or of the inline function's first line
// (245). Our version has the inline function's first line there. 289 is the closing brace of `if (texflush)`: the last word is on 288, the function ends on 295, and the prototype has the same distances (234, 235, 238, 241).
// XGRA's retail game has the same record there (201, its function ends on 206). So something at that brace, or right behind it, left the copy.
// Tried, 22 each time: pDataStart = pData = XMemAlloc() in six orders, with the test on either, as u128 *, void *, u32, const, register, in a block of its own; the call with casts to u32, u64, long and (u8 *), a mask, a comma,
// `? :`, &pDataStart[0], `pData = pDataStart` as the argument; qwc as u32 and cast; `pDataStart += qwc * 4`, `pData = pDataStart` or `qwc = 0` behind the call; `texflush` with and without != 0; X_FILTER_NEAREST as a case (89);
// a starting value of NULL or 0 for each local of XRenderSetupPass and for pTex, pMat, pPass and pData here (pDataStart here: 32).
// Worse: `pDataStart = pData = XMemAlloc()` with the test on pDataStart (80), pDataStart++ in the call or set to NULL or pData behind it (308), --qwc (176), qwc++ (149), (u16) qwc (171), pDataStart as u64 or long (243, 241), masked with ~0xF (105), pData = pDataStart in front of the call (198), pData - qwc * 4 (239), `do { } while (0)` in front of the
// call, around it, around both calls, around the test or in it (417 to 426), behind the call (24).
//
// XRenderSetupPass (lines 206 to 295) goes behind XRenderBuildTextureMatrixForTexMatOnly in xrender_ps2.c, XRenderObject between XRenderGetViewScreenMat and XRenderLine.
// The five XVu0 functions belong in inc/xlibvu0_ps2.inl (original lines 150, 315 to 318, 377, 744 and 1284 to 1293). They stand here because no other function uses them. Every instruction of theirs is right.

#include "common.h"
#include "xlibvu0_ps2.inl"
#include "xdma_ps2.inl"
#include "xmem_ps2.inl"
#include "maths/inc/vecmat.h"

/*
================
XVu0MulMatrixNoTrans

m0 = m1 * m2 without the movement of m2: the last row becomes 0, 0, 0, 1
================
*/
static inline void XVu0MulMatrixNoTrans(float (*m0)[4], float (*m1)[4], float (*m2)[4])
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf5, 0x10(%1)\n"
        "lqc2         vf6, 0x20(%1)\n"
        "lqc2         vf7, 0x30(%1)\n"
        "lqc2         vf8, 0x00(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x00(%0)\n"
        "lqc2         vf8, 0x10(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x10(%0)\n"
        "lqc2         vf8, 0x20(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x20(%0)\n"
        "sqc2         vf0, 0x30(%0)\n"
        : : "r"(m0), "r"(m1), "r"(m2));
}

/*
================
XVu0Normalize

Gives v1 the length 1. w stays as it is
================
*/
static inline void XVu0Normalize(float *v0, float *v1)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "vmul.xyz     vf5, vf4, vf4\n"
        "vaddy.x      vf5, vf5, vf5y\n"
        "vaddz.x      vf5, vf5, vf5z\n"
        "vrsqrt       Q, vf0w, vf5x\n"
        "vsub.xyzw    vf6, vf0, vf0\n"
        "vaddw.xyzw   vf6, vf6, vf4w\n"
        "vwaitq\n"
        "vmulq.xyz    vf6, vf4, Q\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1));
}

/*
================
XVu0TransposeMatrix

Copies a matrix, transposed. m0 may be m1
================
*/
static inline void XVu0TransposeMatrix(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lq           $8, 0x00(%1)\n"
        "lq           $9, 0x10(%1)\n"
        "lq           $10, 0x20(%1)\n"
        "lq           $11, 0x30(%1)\n"
        "pextlw       $12, $9, $8\n"
        "pextuw       $13, $9, $8\n"
        "pextlw       $14, $11, $10\n"
        "pextuw       $15, $11, $10\n"
        "pcpyld       $8, $14, $12\n"
        "pcpyud       $9, $12, $14\n"
        "pcpyld       $10, $15, $13\n"
        "pcpyud       $11, $13, $15\n"
        "sq           $8, 0x00(%0)\n"
        "sq           $9, 0x10(%0)\n"
        "sq           $10, 0x20(%0)\n"
        "sq           $11, 0x30(%0)\n"
        : : "r"(m0), "r"(m1) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15");
}

/*
================
XVu0CopyMatrixNegY

Copies a matrix with y upside down
================
*/
static inline void XVu0CopyMatrixNegY(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lqc2         vf6, 0x00(%1)\n"
        "lqc2         vf7, 0x10(%1)\n"
        "lqc2         vf8, 0x20(%1)\n"
        "lqc2         vf9, 0x30(%1)\n"
        "vsub.y       vf6, vf0, vf6\n"
        "vsub.y       vf7, vf0, vf7\n"
        "vsub.y       vf8, vf0, vf8\n"
        "vsub.y       vf9, vf0, vf9\n"
        "sqc2         vf6, 0x00(%0)\n"
        "sqc2         vf7, 0x10(%0)\n"
        "sqc2         vf8, 0x20(%0)\n"
        "sqc2         vf9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1));
}

/*
================
XVu0NormalLightMatrix

The matrix that turns a normal into its cosines to the directions of three lights
================
*/
static inline void XVu0NormalLightMatrix(float (*m)[4], float *l0, float *l1, float *l2)
{
    sceVu0FVECTOR t;

    XVu0ScaleVector(t, l0, -1.0f);
    XVu0Normalize((float *) m, t);
    XVu0ScaleVector(t, l1, -1.0f);
    XVu0Normalize(m[1], t);
    XVu0ScaleVector(t, l2, -1.0f);
    XVu0Normalize(m[2], t);

    m[3][0] = m[3][1] = m[3][2] = 0.0f;
    m[3][3] = 1.0f;

    XVu0TransposeMatrix(m, m);
}

/*
================
XRenderSetupPass

Adds the GS registers of a pass to the DMA list: how the texture repeats and is filtered, the texture, how it blends, where it is drawn, and the fog's colour
================
*/
static inline void XRenderSetupPass(u32 xtxFlags, u64 tex0, u64 alpha, u64 frame, u64 fogcol, s32 texflush)
{
    sXClass *pXClass = &gXClass;
    s32 qwc;
    u32 *pDataStart;
    u32 *pData;
    u32 clamp;

    XDMAAddFlush(X_VIF1);

    qwc = 7;
    if (texflush != 0) {
        qwc++;
    }
    pDataStart = XMemAlloc(qwc * 16);
    if (!pDataStart) {
        return;
    }
    pData = pDataStart;

    *pData++ = (qwc - 1) | 0x8000;
    *pData++ = 0x10000000;
    *pData++ = 14;
    *pData++ = 0;

    clamp = 5;
    if (xtxFlags & 1) {
        clamp &= 0xC;
    }
    if (xtxFlags & 2) {
        clamp &= 3;
    }
    *pData++ = clamp;
    *pData++ = 0;
    *pData++ = SCE_GS_CLAMP_1;
    *pData++ = 0;

    *pData = 0;
    switch (pXClass->maxFilter) {
    case X_FILTER_BILINEAR:
    case X_FILTER_TRILINEAR:
        *pData = 0x20;
        break;
    }
    switch (pXClass->minFilter) {
    case X_FILTER_BILINEAR:
        *pData |= 0x100;
        break;
    case X_FILTER_TRILINEAR:
        *pData |= 0x140;
        break;
    }
    if (gMips > 3) {
        gMips = 3;
    }
    *pData++ |= gLCM | (gMips << 2) | (gL << 19) | 0x200;
    *pData++ = gK;
    *pData++ = SCE_GS_TEX1_1;
    *pData++ = 0;

    *pData++ = tex0;
    *pData++ = tex0 >> 32;
    *pData++ = SCE_GS_TEX0_1;
    *pData++ = 0;

    *pData++ = alpha;
    *pData++ = alpha >> 32;
    *pData++ = SCE_GS_ALPHA_1;
    *pData++ = 0;

    *pData++ = frame;
    *pData++ = frame >> 32;
    *pData++ = SCE_GS_FRAME_1;
    *pData++ = 0;

    *pData++ = fogcol;
    *pData++ = 0;
    *pData++ = SCE_GS_FOGCOL;
    *pData++ = 0;

    if (texflush != 0) {
        *pData++ = 0;
        *pData++ = 0;
        *pData++ = SCE_GS_TEXFLUSH;
        *pData++ = 0;
    }

    XDMAAddRefDirect(X_VIF1, pDataStart, qwc);
    XDMAAddFlush(X_VIF1);
}

/*
================
XRenderObject

Draws a model: adds the state, the VU1 program and the vertices of each pass of its materials to the DMA list
================
*/
void XRenderObject(sXMD *pObject)
{
    sXClass *pXClass = &gXClass;
    sXMatrices *pXMatrices = &gXMatrices;
    s32 mat;
    s32 pass;
    s32 vertices;
    s32 startVertex;
    u32 sendQWC;
    s32 useTexture;
    s32 useFog;
    u32 dataOffset;
    sXMDMat *pMat;
    sXMDMatPass *pPass;
    u32 *pStateData;
    sceVu0FMATRIX revYMat;
    sceVu0FMATRIX textureMat;    // unused in the original as well: the debug info and the stack frame have it
    u32 *pData;
    u32 *pDataStart;
    u128 giftag;
    u64 alpha;
    u64 frame;
    u64 prim;
    u64 fogcol;
    s32 uploaded;
    s32 needNormals;
    s32 offsets;
    s32 vertsPerBlock;
    s32 white;
    s32 i;
    eXTexCoordMode texCoordMode;
    s32 useTexMat;
    f32 *pXYZ;
    f32 *pUV[4];
    f32 *pRGB;
    f32 *pNorm;
    u64 tex0;
    u32 rgbFormat;
    u32 sendRGBQWC;
    s32 enableSpecular;
    sXTexture *pTex;

    rgbFormat = 0xC000000;
    if (pObject->flags >> 16 >= 2) {
        rgbFormat = 0xE000000;
    }

    pXClass->dirtyRenderStates &= 0xFFFFF597;

    pStateData = XRenderStateData();
    if (pStateData) {
        XDMAAddCall(X_VIF1, pStateData);
    }

    XVu0UnitMatrix(revYMat);
    revYMat[1][1] = -1.0f;

    XVu0CopyMatrix((float (*)[4]) pXMatrices, (float (*)[4]) XGetModel());
    XVu0CopyMatrix(pXMatrices->worldView, (float (*)[4]) XGetView());
    XVu0MulMatrixNegY(pXMatrices->localView, pXMatrices->worldView, (float (*)[4]) pXMatrices);

    XVu0MulMatrix(pXMatrices->localScreen, pXClass->projViewScreen, pXMatrices->localView);

    if (pXClass->renderState[X_CLIPPING]) {
        XVu0MulMatrixNegY(pXMatrices->localClip, pXClass->projViewClip, pXMatrices->localView);
        XVu0CopyMatrixNegY(pXMatrices->clipScreen, pXClass->projClipScreen);
    }

    if (pXClass->renderState[X_LIGHTING]) {
        XVu0NormalLightMatrix(pXMatrices->localLight, pXClass->lights[1].direction, pXClass->lights[2].direction,
                pXClass->lights[3].direction);
        XVu0MulMatrixNoTrans(pXMatrices->localLight, pXMatrices->localLight, (float (*)[4]) pXMatrices);

        XVu0LightColorMatrix(pXMatrices->lightColor, pXClass->lights[1].color, pXClass->lights[2].color,
                pXClass->lights[3].color, pXClass->lights[0].color);
    }

    for (mat = 0; mat < pObject->materials; mat++) {
        pMat = pObject->pMaterialList[mat];

        if (!(pObject->flags & 2)) {
            pXYZ = pMat->format.flexible.pXYZ;
            pUV[0] = pMat->format.flexible.pUV[0];
            pUV[1] = pMat->format.flexible.pUV[1];
            pUV[2] = pMat->format.flexible.pUV[2];
            pUV[3] = pMat->format.flexible.pUV[3];
            pRGB = pMat->format.flexible.pRGB;
            pNorm = pMat->format.flexible.pNorm;

            if (pObject->flags & 1) {
                if (rgbFormat == 0xC000000) {
                    XRenderDepthSort(pXMatrices->localView, &pXYZ, (f32 ***) pUV, &pRGB, &pNorm, pMat->vertices);
                } else {
                    XRenderDepthSortV2(pXMatrices->localView, &pXYZ, (f32 ***) pUV, &pRGB, &pNorm, pMat->vertices);
                }
            }
        }

        for (pass = 0; pass < pMat->numPasses && pass < pXClass->maxPasses; pass++) {
            pPass = &pMat->pass[pass];
            pTex = pPass->pTexture;

            if (pXClass->renderState[X_CLIPPING]) {
                pXClass->clippedVertsDrawn += pMat->vertices;
            } else {
                pXClass->vertsDrawn += pMat->vertices;
            }

            useTexture = 0;
            enableSpecular = 0;
            frame = pXClass->currFrameReg;
            fogcol = pXClass->fogR | (pXClass->fogG << 8) | (pXClass->fogB << 16);
            switch (pPass->blend) {
            case X_BLEND_NONE:
                alpha = 0;
                break;
            case X_BLEND_ADDITIVE:
                alpha = ((u64) pXClass->alphaAddAmount << 32) + 0x68;
                fogcol = 0;
                break;
            case X_BLEND_SUBTRACTIVE:
                alpha = 0x80000000A1L;
                fogcol = 0;
                break;
            case X_BLEND_ALPHACHANNEL:
                alpha = 0x8300000044L;
                break;
            case X_BLEND_DSTALPHACHANNEL:
                alpha = 0x8000000054L;
                break;
            case X_BLEND_ALPHAMASK:
                alpha = 0;
                frame |= 0xFFFFFF00000000L;
                break;
            case X_BLEND_DSTALPHAADDITIVE:
                alpha = 0x1000000058L;
                fogcol = 0;
                break;
            case X_BLEND_BUMP:
                break;
            case X_BLEND_SPECULAR:
                alpha = 0x8000000029L;
                fogcol = 0;
                enableSpecular = 1;
                break;
            default:
                break;
            }

            switch (pPass->texCoordMode) {
            case X_TEXCOORD_PASS_THRU:
                if (pXClass->renderState[X_TEXTURE_MATRIX_0 + pass]) {
                    useTexMat = 1;
                } else {
                    useTexMat = 0;
                }
                texCoordMode = X_TEXCOORD_PASS_THRU;
                break;
            case X_TEXCOORD_USE_NORMAL:
                useTexMat = 1;
                texCoordMode = X_TEXCOORD_USE_NORMAL;
                break;
            case X_TEXCOORD_USE_REFLECTION:
                useTexMat = 1;
                texCoordMode = X_TEXCOORD_USE_REFLECTION;
                break;
            case X_TEXCOORD_USE_POSITION:
                break;
            default:
                break;
            }

            white = 0;
            if (pXClass->renderState[X_WHITE] || (pMat->selfIllumination == 1.0f && pass == 1)) {
                white = 1;
            }

            if (pXClass->renderState[X_WHITE]) {
                alpha = 0;
            }

            if (pTex && pXClass->renderState[X_WHITE] == 0) {
                gMips = pTex->mipLevels;
                if (gMips > 8) {
                    gMips = 0;
                }
                if (gMips > 3) {
                    gMips = 3;
                }

                useTexture = 1;
                uploaded = XTexEnsureResident(pTex);

                if ((int) pTex == -1) {
                    // the picture that is being drawn
                    tex0 = SCE_GS_SET_TEX0(pXClass->drawEnv.frame1.FBP * 32, MAX(1, pXClass->videoWidth / 64), 0,
                            XTexBitCount(pXClass->videoWidth), XTexBitCount(pXClass->videoHeight), 0, 0, 0, 0, 0, 0, 0);

                    XRenderSetupPass(0, tex0, alpha, frame, fogcol, uploaded);
                } else if ((int) pTex == -2) {
                    // the picture on the screen
                    tex0 = SCE_GS_SET_TEX0(0, MAX(1, pXClass->videoWidth / 64), 2, XTexBitCount(pXClass->videoWidth),
                            XTexBitCount(pXClass->videoHeight), 0, 0, 0, 0, 0, 0, 0);

                    XRenderSetupPass(0, tex0, alpha, frame, fogcol, uploaded);
                } else {
                    pTex = ATXManager_CheckXTX(pTex);

                    XRenderSetupPass(pTex->flags, pTex->tex0_1, alpha, frame, fogcol, uploaded);
                }
            } else {
                XRenderSetupPass(0, 0, alpha, frame, fogcol, 0);
            }

            XRenderSetupVU(&offsets, &needNormals, &useFog, useTexMat, texCoordMode, enableSpecular, pass);

            if (pObject->flags & 2) {
                XDMAAddCall(X_VIF1, pMat->format.fixed.pDMA[pass]);
            } else {
                if (pXClass->renderState[X_CLIPPING]) {
                    vertsPerBlock = offsets == 1 ? 74 : 54;
                } else {
                    vertsPerBlock = offsets == 1 ? 82 : 62;
                }

                if (white) {
                    if (rgbFormat == 0xC000000) {
                        pRGB = XMemAlloc(pMat->vertices * 16);
                        if (!pRGB) {
                            return;
                        }
                        for (i = 0; i < pMat->vertices * 4; i += 4) {
                            ((u32 *) pRGB)[i] = 255;
                            ((u32 *) pRGB)[i + 1] = 255;
                            ((u32 *) pRGB)[i + 2] = 255;
                            ((u32 *) pRGB)[i + 3] = 128;
                        }
                    } else {
                        pRGB = XMemAlloc(pMat->vertices * 4);
                        if (!pRGB) {
                            return;
                        }
                        for (i = 0; i < pMat->vertices; i++) {
                            ((u32 *) pRGB)[i] = 0x80FFFFFF;
                        }
                    }
                }

                startVertex = 0;
                vertices = vertsPerBlock;
                if (vertices > pMat->vertices) {
                    vertices = pMat->vertices;
                }
                while (vertices - 2 > startVertex) {
                    sendQWC = vertices - startVertex;
                    if (rgbFormat == 0xC000000) {
                        sendRGBQWC = sendQWC;
                    } else {
                        sendRGBQWC = (sendQWC + 3) >> 2;
                    }
                    dataOffset = startVertex * 4;

                    pDataStart = pData = XMemAlloc(16);
                    if (!pDataStart) {
                        return;
                    }
                    *pData++ = sendQWC | 0x8000;

                    prim = pXClass->gsPrimType | 8;
                    if (alpha) {
                        prim |= 0x40;
                    }
                    if (useTexture) {
                        prim |= 0x10;
                    }
                    if (useFog) {
                        prim |= 0x20;
                    }
                    *pData++ = (int) ((prim << 15) | 0x30004000);

                    *pData++ = 1042;
                    *pData++ = 0;
                    {
                        u128 *pBigData;

                        pBigData = (u128 *) pData;
                        memcpy(pBigData, &giftag, sizeof(giftag));
                    }
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 1, 0x8000, 0xC000000, 1);

                    if (pXClass->renderState[X_CLIPPING] || gDMATest) {
                        if (offsets == 1) {
                            if (rgbFormat == 0xC000000) {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat, sendQWC);
                            } else {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat,
                                        sendRGBQWC << 2);
                            }
                            if (needNormals) {
                                XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, (sendQWC * 2 + 1) | 0x8000, 0xC000000, sendQWC);
                            } else {
                                XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, (sendQWC * 2 + 1) | 0x8000, 0xC000000, sendQWC);
                            }
                            XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                        } else {
                            if (rgbFormat == 0xC000000) {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat, sendRGBQWC);
                            } else {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat,
                                        sendRGBQWC << 2);
                            }
                            XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                            XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, (sendQWC * 2 + 1) | 0x8000, 0xC000000, sendQWC);
                            XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, (sendQWC * 3 + 1) | 0x8000, 0xC000000, sendQWC);
                        }
                    } else {
                        if (offsets == 1) {
                            if (rgbFormat == 0xC000000) {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat, sendRGBQWC);
                            } else {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat,
                                        sendRGBQWC << 2);
                            }
                            if (needNormals) {
                                XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, (sendQWC * 2 + 1) | 0x8000, 0xC000000, sendQWC);
                            } else {
                                XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, (sendQWC * 2 + 1) | 0x8000, 0xC000000, sendQWC);
                            }
                            XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                        } else {
                            if (rgbFormat == 0xC000000) {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat, sendRGBQWC);
                            } else {
                                XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, (sendQWC + 1) | 0x8000, rgbFormat,
                                        sendRGBQWC << 2);
                            }
                            XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                            XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, (sendQWC * 2 + 1) | 0x8000, 0xC000000, sendQWC);
                            XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, (sendQWC * 3 + 1) | 0x8000, 0xC000000, sendQWC);
                        }
                    }

                    startVertex = vertices - 2;
                    vertices = startVertex + vertsPerBlock;
                    if (vertices > pMat->vertices) {
                        vertices = pMat->vertices;
                    }

                    XDMAAddMSCNT(X_VIF1);
                }
            }
        }
    }

    pXClass->dirtyRenderStates |= 0xA69;
}
