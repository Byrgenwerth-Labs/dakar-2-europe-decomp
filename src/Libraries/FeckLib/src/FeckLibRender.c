// FeckLibRender.c -- draws the menu library's sprites, texts, animations, models and layers, between two of their states

#include "common.h"
#include "maths/inc/qtn.h"
#include "maths/inc/maths.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "utility/inc/Utility.h"

sFeckLibRenderClass gFeckLibRenderVar;

// the original does this on one line
#define LERP_BYTE(from, to, frac) (((from) / 255.0f + ((to) / 255.0f - (from) / 255.0f) * (frac)) * 255.0f)
#define LERP_COLOUR(dst, from, to, frac) \
    COLOUR_B(dst) = LERP_BYTE(COLOUR_B(from), COLOUR_B(to), frac); \
    COLOUR_G(dst) = LERP_BYTE(COLOUR_G(from), COLOUR_G(to), frac); \
    COLOUR_R(dst) = LERP_BYTE(COLOUR_R(from), COLOUR_R(to), frac); \
    COLOUR_A(dst) = LERP_BYTE(COLOUR_A(from), COLOUR_A(to), frac)

/*
================
FeckLibRenderLERPVerts

The corners between two sets. frac goes from 0 for pFromVerts to 1 for pToVerts, as in all functions here
================
*/
void FeckLibRenderLERPVerts(sVec2 *pDstVerts, sVec2 *pToVerts, sVec2 *pFromVerts, f32 frac)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        pDstVerts[i].x = pFromVerts[i].x + (pToVerts[i].x - pFromVerts[i].x) * frac;
        pDstVerts[i].y = pFromVerts[i].y + (pToVerts[i].y - pFromVerts[i].y) * frac;
    }
}

/*
================
FeckLibRenderLERPFeckObject

The colour between those of two objects
================
*/
void FeckLibRenderLERPFeckObject(sFeckObject *pDstObject, sFeckObject *pToObj, sFeckObject *pFromObj, f32 frac)
{
    LERP_COLOUR(pDstObject->colour, pFromObj->colour, pToObj->colour, frac);
}

/*
================
FeckLibRenderLERPSpriteStates

A sprite's state between two others
================
*/
void FeckLibRenderLERPSpriteStates(sFeckObjectSpriteState *pDstState, sFeckObjectSpriteState *pToState, sFeckObjectSpriteState *pFromState, f32 frac)
{
    FeckLibRenderLERPVerts(pDstState->vert, pToState->vert, pFromState->vert, frac);

    LERP_COLOUR(pDstState->colour, pFromState->colour, pToState->colour, frac);

    pDstState->aboutX = pFromState->aboutX + (pToState->aboutX - pFromState->aboutX) * frac;
    pDstState->aboutY = pFromState->aboutY + (pToState->aboutY - pFromState->aboutY) * frac;
    pDstState->height = pFromState->height + (int) ((pToState->height - pFromState->height) * frac);
    pDstState->rotAngle = pFromState->rotAngle + (pToState->rotAngle - pFromState->rotAngle) * frac;

    pDstState->uOffset = pFromState->uOffset + (pToState->uOffset - pFromState->uOffset) * frac;
    pDstState->vOffset = pFromState->vOffset + (pToState->vOffset - pFromState->vOffset) * frac;

    pDstState->pTexture = pToState->pTexture;
}

/*
================
FeckLibRenderLERPAnimStates

An animation's state between two others
================
*/
void FeckLibRenderLERPAnimStates(sFeckObjectAnimState *pDstState, sFeckObjectAnimState *pToState, sFeckObjectAnimState *pFromState, f32 frac)
{
    LERP_COLOUR(pDstState->colour, pFromState->colour, pToState->colour, frac);

    pDstState->origin.x = pFromState->origin.x + (pToState->origin.x - pFromState->origin.x) * frac;
    pDstState->origin.y = pFromState->origin.y + (pToState->origin.y - pFromState->origin.y) * frac;
    pDstState->origin.z = pFromState->origin.z + (pToState->origin.z - pFromState->origin.z) * frac;

    pDstState->rotMat.Xx = pFromState->rotMat.Xx + (pToState->rotMat.Xx - pFromState->rotMat.Xx) * frac;
    pDstState->rotMat.Xy = pFromState->rotMat.Xy + (pToState->rotMat.Xy - pFromState->rotMat.Xy) * frac;
    pDstState->rotMat.Xz = pFromState->rotMat.Xz + (pToState->rotMat.Xz - pFromState->rotMat.Xz) * frac;
    pDstState->rotMat.Yx = pFromState->rotMat.Yx + (pToState->rotMat.Yx - pFromState->rotMat.Yx) * frac;
    pDstState->rotMat.Yy = pFromState->rotMat.Yy + (pToState->rotMat.Yy - pFromState->rotMat.Yy) * frac;
    pDstState->rotMat.Yz = pFromState->rotMat.Yz + (pToState->rotMat.Yz - pFromState->rotMat.Yz) * frac;
    pDstState->rotMat.Zx = pFromState->rotMat.Zx + (pToState->rotMat.Zx - pFromState->rotMat.Zx) * frac;
    pDstState->rotMat.Zy = pFromState->rotMat.Zy + (pToState->rotMat.Zy - pFromState->rotMat.Zy) * frac;
    pDstState->rotMat.Zz = pFromState->rotMat.Zz + (pToState->rotMat.Zz - pFromState->rotMat.Zz) * frac;
}

/*
================
FeckLibRenderLERPTextStates

A text's state between two others
================
*/
void FeckLibRenderLERPTextStates(sFeckObjectTextState *pDstState, sFeckObjectTextState *pToState, sFeckObjectTextState *pFromState, f32 frac)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        pDstState->vert[i].x = pFromState->vert[i].x + (pToState->vert[i].x - pFromState->vert[i].x) * frac;
        pDstState->vert[i].y = pFromState->vert[i].y + (pToState->vert[i].y - pFromState->vert[i].y) * frac;
    }
    LERP_COLOUR(pDstState->colour, pFromState->colour, pToState->colour, frac);

    pDstState->zoom = pFromState->zoom + (int) ((pToState->zoom - pFromState->zoom) * frac);

    pDstState->scrollRate.x = pFromState->scrollRate.x + (pToState->scrollRate.x - pFromState->scrollRate.x) * frac;
    pDstState->scrollRate.y = pFromState->scrollRate.y + (pToState->scrollRate.y - pFromState->scrollRate.y) * frac;
}

/*
================
FeckLibRenderLERPSpriteState

The state in which a sprite is drawn, between its old and its new one. The state can also have a fraction itself
================
*/
void FeckLibRenderLERPSpriteState(sFeckObjectSpriteState *pDstState, sFeckObjectSprite *pSprite, f32 renderFrac)
{
    f32 frac;

    if (renderFrac == 0.0f) {
        memcpy(pDstState, &pSprite->state[(int) pSprite->objHead.prevState], sizeof(*pDstState));
    } else {
        if (renderFrac >= 1.0f) {
            memcpy(pDstState, &pSprite->state[(int) pSprite->objHead.state], sizeof(*pDstState));
        } else {
            sFeckObjectSpriteState *pStateFrom;
            sFeckObjectSpriteState *pStateTo;

            pStateFrom = &pSprite->state[(int) pSprite->objHead.prevState];
            pStateTo = &pSprite->state[(int) pSprite->objHead.state];

            frac = renderFrac;

            FeckLibRenderLERPSpriteStates(pDstState, pStateTo, pStateFrom, frac);
        }
    }
}

/*
================
FeckLibRenderLERPAnimState

The state in which an animation is drawn, between its old and its new one
================
*/
void FeckLibRenderLERPAnimState(sFeckObjectAnimState *pDstState, sFeckObjectAnim *pAnim, f32 renderFrac)
{
    f32 frac;

    if (renderFrac == 0.0f) {
        memcpy(pDstState, &pAnim->state[(int) pAnim->objHead.prevState], sizeof(*pDstState));
    } else {
        if (renderFrac >= 1.0f) {
            memcpy(pDstState, &pAnim->state[(int) pAnim->objHead.state], sizeof(*pDstState));
        } else {
            sFeckObjectAnimState *pStateFrom;
            sFeckObjectAnimState *pStateTo;

            pStateFrom = &pAnim->state[(int) pAnim->objHead.prevState];
            pStateTo = &pAnim->state[(int) pAnim->objHead.state];

            frac = renderFrac;

            FeckLibRenderLERPAnimStates(pDstState, pStateTo, pStateFrom, frac);
        }
    }
}

/*
================
FeckLibRenderLERPLayerStates

A layer's state between two others
================
*/
void FeckLibRenderLERPLayerStates(sFeckObjectLayerState *pDstState, sFeckObjectLayerState *pToState, sFeckObjectLayerState *pFromState, f32 frac)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        pDstState->vert[i].x = pFromState->vert[i].x + (pToState->vert[i].x - pFromState->vert[i].x) * frac;
        pDstState->vert[i].y = pFromState->vert[i].y + (pToState->vert[i].y - pFromState->vert[i].y) * frac;
    }
    LERP_COLOUR(pDstState->colour, pFromState->colour, pToState->colour, frac);

    pDstState->pTexture = pToState->pTexture;
}

/*
================
FeckLibRenderLERPLayerState

The state in which a layer is drawn, between its old and its new one
================
*/
void FeckLibRenderLERPLayerState(sFeckObjectLayerState *pDstState, sFeckObjectLayer *pLayer, f32 renderFrac)
{
    f32 frac;

    if (renderFrac == 0.0f) {
        memcpy(pDstState, &pLayer->state[(int) pLayer->objHead.prevState], sizeof(*pDstState));
    } else {
        if (renderFrac >= 1.0f) {
            memcpy(pDstState, &pLayer->state[(int) pLayer->objHead.state], sizeof(*pDstState));
        } else {
            sFeckObjectLayerState *pStateFrom;
            sFeckObjectLayerState *pStateTo;

            pStateFrom = &pLayer->state[(int) pLayer->objHead.prevState];
            pStateTo = &pLayer->state[(int) pLayer->objHead.state];

            frac = renderFrac;
            FeckLibRenderLERPLayerStates(pDstState, pStateTo, pStateFrom, frac);
        }
    }
}

/*
================
FeckLibRenderLERPTextState

The state in which a text is drawn, between its old and its new one
================
*/
void FeckLibRenderLERPTextState(sFeckObjectTextState *pDstState, sFeckObjectText *pText, f32 renderFrac)
{
    f32 frac;

    if (renderFrac == 0.0f) {
        memcpy(pDstState, &pText->state[(int) pText->objHead.prevState], sizeof(*pDstState));
    } else {
        if (renderFrac >= 1.0f) {
            memcpy(pDstState, &pText->state[(int) pText->objHead.state], sizeof(*pDstState));
        } else {
            sFeckObjectTextState *pStateFrom;
            sFeckObjectTextState *pStateTo;

            pStateFrom = &pText->state[(int) pText->objHead.prevState];
            pStateTo = &pText->state[(int) pText->objHead.state];

            frac = renderFrac;
            FeckLibRenderLERPTextStates(pDstState, pStateTo, pStateFrom, frac);
        }
    }
}

/*
================
FeckLibRenderLERPSprite

A sprite between that of the old menu and that of the new one
================
*/
void FeckLibRenderLERPSprite(sFeckObjectSprite *pDstSprite, sFeckObjectSpriteState *pDstState,
        sFeckObjectSprite *pToSprite, sFeckObjectSprite *pFromSprite, f32 frac)
{
    sFeckObjectSpriteState stateTo;
    sFeckObjectSpriteState stateFrom;

    // BUG: pToSprite without the & is meant. This copies what stands on the stack
    memcpy(pDstSprite, &pToSprite, sizeof(*pDstSprite));
    memcpy(pDstState, &pToSprite->state[(int) pToSprite->objHead.state], sizeof(*pDstState));

    FeckLibRenderLERPFeckObject((sFeckObject *) pDstSprite, (sFeckObject *) pToSprite, (sFeckObject *) pFromSprite,
            frac);

    FeckLibRenderLERPSpriteState(&stateTo, pToSprite, pToSprite->objHead.renderFrac);
    FeckLibRenderLERPSpriteState(&stateFrom, pFromSprite, pFromSprite->objHead.renderFrac);

    FeckLibRenderLERPSpriteStates(pDstState, &stateTo, &stateFrom, frac);
}

/*
================
FeckLibRenderLERPLayer

A layer between that of the old menu and that of the new one
================
*/
void FeckLibRenderLERPLayer(sFeckObjectLayer *pDstLayer, sFeckObjectLayerState *pDstState, sFeckObjectLayer *pToLayer,
        sFeckObjectLayer *pFromLayer, f32 frac)
{
    sFeckObjectLayerState stateTo;
    sFeckObjectLayerState stateFrom;

    if (pDstLayer) {
        FeckLibRenderLERPFeckObject((sFeckObject *) pDstLayer, (sFeckObject *) pToLayer, (sFeckObject *) pFromLayer,
                frac);
    }

    FeckLibRenderLERPLayerState(&stateTo, pToLayer, pToLayer->objHead.renderFrac);
    FeckLibRenderLERPLayerState(&stateFrom, pFromLayer, pFromLayer->objHead.renderFrac);

    FeckLibRenderLERPLayerStates(pDstState, &stateTo, &stateFrom, frac);
}

/*
================
FeckLibRenderMoveVerts

Moves four corners
================
*/
void FeckLibRenderMoveVerts(sVec2 *pVerts, f32 x, f32 y)
{
    pVerts->x += x;
    pVerts->y += y;
    pVerts++;
    pVerts->x += x;
    pVerts->y += y;
    pVerts++;
    pVerts->x += x;
    pVerts->y += y;
    pVerts++;
    pVerts->x += x;
    pVerts->y += y;
}

/*
================
FeckLibRenderSpriteUV

Draws a texture with the given corners and texture coordinates
================
*/
void FeckLibRenderSpriteUV(sFeckColour colour, sFeckTexture *pTexture, sVec2 *verts, sVec2 *texCoords)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    sXSprite sprite;

    MODULATE_COLOUR(colour, pG->objectColour);

    sprite.pos[0].x = verts[0].x;
    sprite.pos[0].y = verts[0].y;
    sprite.pos[0].z = 0.1f;
    sprite.texture[0].x = texCoords[0].x;
    sprite.texture[0].y = texCoords[0].y;

    sprite.pos[1].x = verts[1].x;
    sprite.pos[1].y = verts[1].y;
    sprite.pos[1].z = 0.1f;
    sprite.texture[1].x = texCoords[1].x;
    sprite.texture[1].y = texCoords[1].y;

    sprite.pos[2].x = verts[3].x;
    sprite.pos[2].y = verts[3].y;
    sprite.pos[2].z = 0.1f;
    sprite.texture[2].x = texCoords[3].x;
    sprite.texture[2].y = texCoords[3].y;

    sprite.pos[3].x = verts[2].x;
    sprite.pos[3].y = verts[2].y;
    sprite.pos[3].z = 0.1f;
    sprite.texture[3].x = texCoords[2].x;
    sprite.texture[3].y = texCoords[2].y;

    sprite.r = COLOUR_R(colour);
    sprite.g = COLOUR_G(colour);
    sprite.b = COLOUR_B(colour);
    sprite.a = COLOUR_A(colour);

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);
    XSetTexture(0, (sXTexture *) pTexture);

    if (FontCharOnScreen(sprite.pos)) {
        XSprite(&sprite);
    }
}

/*
================
FeckLibRenderSpriteX

Draws a texture with the given corners. bTiledTexture repeats it at its own size, otherwise it is stretched
================
*/
void FeckLibRenderSpriteX(sFeckColour colour, sFeckTexture *pTexture, sVec2 *verts, bool bTiledTexture, f32 uOffset, f32 vOffset)
{
    int i;

    // a tag that can't be a texture's width is the address of the texture itself
    if (pTexture) {
        if (pTexture->tag > 2048) {
            pTexture = (sFeckTexture *) pTexture->tag;
        }
    }

    if (bTiledTexture == false || !pTexture) {
        sVec2 texCoords[4] = {
            { 0.0f, 1.0f },
            { 1.0f, 1.0f },
            { 0.0f, 0.0f },
            { 1.0f, 0.0f }
        };

        if (pTexture) {
            texCoords[0].y = ((sXTexture *) pTexture)->height;
            texCoords[1].y = ((sXTexture *) pTexture)->height;
            texCoords[1].x = ((sXTexture *) pTexture)->width;
            texCoords[3].x = ((sXTexture *) pTexture)->width;

            if (uOffset != 0.0f || vOffset != 0.0f) {
                bTiledTexture = true;
                for (i = 0; i < 4; i++) {
                    texCoords[i].x += uOffset * ((sXTexture *) pTexture)->width;
                    texCoords[i].y += vOffset * ((sXTexture *) pTexture)->height;
                }
            }
        }

        XTexClamp(bTiledTexture ? X_CLAMP_REPEAT : X_CLAMP_CLAMP);

        FeckLibRenderSpriteUV(colour, pTexture, verts, texCoords);
    } else {
        sVec2 tiled[4];
        f32 texX;
        f32 texY;

        texX = verts[1].x - verts[0].x;
        texY = (verts[2].y - verts[0].y) * 1.5f;

        XTexClamp(X_CLAMP_REPEAT);

        tiled[0].x = 0.0f;
        tiled[0].y = texY;
        tiled[1].x = texX;
        tiled[1].y = texY;
        tiled[2].x = 0.0f;
        tiled[2].y = 0.0f;
        tiled[3].x = texX;
        tiled[3].y = 0.0f;

        for (i = 0; i < 4; i++) {
            tiled[i].x += uOffset * ((sXTexture *) pTexture)->width;
            tiled[i].y += vOffset * ((sXTexture *) pTexture)->height;
        }

        FeckLibRenderSpriteUV(colour, pTexture, verts, tiled);
    }
}

/*
================
FeckLibRenderSubScissor

Cuts off what is drawn at this box, but no further out than that of the layer
================
*/
void FeckLibRenderSubScissor(s32 left, s32 top, s32 right, s32 bottom)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    s32 temp;

    left = MAX(pG->left, left);
    top = MAX(pG->top, top);

    right = MIN(pG->right, right);
    bottom = MIN(pG->bottom, bottom);

    if (right < left) {
        temp = right;
        right = left;
        left = temp;
    }
    if (bottom < top) {
        temp = bottom;
        bottom = top;
        top = temp;
    }

    if (right == left || bottom == top) {
        XScissor(0, 0, 1, 1);
        return;
    }

    temp = bottom - top;
    if (temp > 510) {
        temp = 510;
    }
    XScissor(left, top, right - left, temp);
}

/*
================
FeckLibRenderLayer

Draws a layer with all its objects
================
*/
void FeckLibRenderLayer(sFeckObjectLayer *pLayer)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    sFeckObject *pObj;
    sFeckObjectLayerState layerState;
    s32 state;
    bool bGreyedOutObject;
    f32 smoothMenuFrac;
    f32 smoothRenderFrac;
    u32 storeGlobalColour;

    pObj = (sFeckObject *) pLayer;

    state = (int) pObj->state;

    bGreyedOutObject = false;

    smoothMenuFrac = (sinf((gFeckLibVar.menuFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;
    smoothRenderFrac = (sinf((pLayer->objHead.renderFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;

    pG->pLayer = pLayer;
    pG->pObj = pObj;

    gFeckLibVar.pCurrentLayer = pLayer;

    if (pObj->objectFlags & FECK_OBJ_FULL_SCREEN) {
        pLayer->state[state].vert[0].x = 0.0f;
        pLayer->state[state].vert[0].y = 0.0f;
        pLayer->state[state].vert[1].x = 640.0f;
        pLayer->state[state].vert[1].y = 0.0f;
        pLayer->state[state].vert[2].x = 0.0f;
        pLayer->state[state].vert[2].y = 512.0f;
        pLayer->state[state].vert[3].x = 640.0f;
        pLayer->state[state].vert[3].y = 512.0f;
    }

    if (pObj->pFadeObject && gFeckLibVar.menuFrac < 1.0f) {
        FeckLibRenderLERPLayer(NULL, &layerState, pLayer, (sFeckObjectLayer *) pLayer->objHead.pFadeObject,
                smoothMenuFrac);
    } else {
        FeckLibRenderLERPLayerState(&layerState, pLayer, smoothRenderFrac);
    }

    if (pObj->objectFlags & FECK_OBJ_GREYED) {
        bGreyedOutObject = true;
        if (pObj->numStates < 3) {
            ((sFeckColourARGB *) &pG->objectColour)->r >>= 1;
            ((sFeckColourARGB *) &pG->objectColour)->g >>= 1;
            ((sFeckColourARGB *) &pG->objectColour)->b >>= 1;
        }
    }

    MODULATE_COLOUR(layerState.colour, pG->objectColour);

    if ((pObj->objectFlags & FECK_OBJ_TEXTURED) && COLOUR_A(layerState.colour)) {
        if (!(pObj->objectFlags & FECK_OBJ_HIDDEN)) {
            FeckLibRenderSpriteX(layerState.colour, layerState.pTexture, layerState.vert,
                    (pObj->objectFlags & FECK_OBJ_TILED) != 0, 0.0f, 0.0f);
        }
    }

    pG->layerX = layerState.vert[0].x;
    pG->layerY = layerState.vert[0].y;

    pG->left = (int) layerState.vert[0].x;
    pG->right = (int) layerState.vert[1].x;
    pG->top = (int) layerState.vert[0].y;
    pG->bottom = (int) layerState.vert[2].y;

    FeckLibRenderSubScissor((int) layerState.vert[0].x, (int) layerState.vert[0].y, (int) layerState.vert[3].x,
            (int) layerState.vert[3].y);

    // no further out than the television of FeckLibRenderDemoFakeTV
    if (gFeckLibVar.currentMenu != 35
            && (gFeckLibResVar.pFeckProject->m_altX == 40 || gFeckLibResVar.pFeckProject->m_altY2 == 480)) {
        FeckLibRenderSubScissor(gFeckLibResVar.pFeckProject->m_altX, gFeckLibResVar.pFeckProject->m_altY,
                gFeckLibResVar.pFeckProject->m_altX2, gFeckLibResVar.pFeckProject->m_altY2);
    }

    storeGlobalColour = pG->objectColour;
    if (pLayer->objHead.objectFlags & FECK_OBJ_COLOURS_CHILDREN) {
        MODULATE_COLOUR(pG->objectColour, layerState.colour);
    }

    if (pLayer->pObjectLst) {
        sVec3 vec3[4];

        vec3[0].x = layerState.vert[0].x;
        vec3[1].x = layerState.vert[1].x;
        vec3[2].x = layerState.vert[2].x;
        vec3[3].x = layerState.vert[3].x;
        vec3[0].y = layerState.vert[0].y;
        vec3[1].y = layerState.vert[1].y;
        vec3[2].y = layerState.vert[2].y;
        vec3[3].y = layerState.vert[3].y;
        if (FontCharOnScreen(vec3)) {
            FeckLibRenderObjects(pLayer->pObjectLst);
        }
    }
    pG->objectColour = storeGlobalColour;

    FeckLibProcessObjectScripts((sFeckObject *) pLayer, FECKLIB_EVENT_PER_FRAME_POST_DISPLAY);

    XScissor(0, 0, (int) pG->renderWidth, (int) pG->renderHeight);

    if (bGreyedOutObject) {
        if (pObj->numStates < 3) {
            ((sFeckColourARGB *) &pG->objectColour)->r *= 2;
            ((sFeckColourARGB *) &pG->objectColour)->g *= 2;
            ((sFeckColourARGB *) &pG->objectColour)->b *= 2;
        }
    }
}

/*
================
FeckLibRenderSprite

Draws a sprite, and in front of it its shadow if it has a height
================
*/
void FeckLibRenderSprite(sFeckObjectSprite *pSprite)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    sFeckObjectSprite sprite;
    sFeckObjectSpriteState state;
    bool bTiled;
    f32 smoothMenuFrac;
    f32 smoothRenderFrac;

    smoothMenuFrac = (sinf((gFeckLibVar.menuFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;
    smoothRenderFrac = (sinf((pSprite->objHead.renderFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;

    if (pSprite->objHead.objectFlags & FECK_OBJ_HIDDEN) {
        return;
    }

    if (pSprite->objHead.pFadeObject && gFeckLibVar.menuFrac < 1.0f) {
        FeckLibRenderLERPSprite(&sprite, &state, pSprite, (sFeckObjectSprite *) pSprite->objHead.pFadeObject,
                smoothMenuFrac);
    } else {
        FeckLibRenderLERPSpriteState(&state, pSprite, smoothRenderFrac);
    }

    if (COLOUR_A(state.colour) == 0) {
        return;
    }

    FeckLibRotateSpriteStateVerts(&state, state.vert);
    FeckLibRenderMoveVerts(state.vert, pG->layerX, pG->layerY);

    bTiled = (pSprite->objHead.objectFlags & FECK_OBJ_TILED) != 0;

    if (state.height) {
        sFeckMenu *pMenu = FeckLibCurrentMenu();
        sFeckColour colour = state.colour;
        f32 x = 2.0f;
        f32 y = 2.0f;

        if (pMenu) {
            f32 shadowDir = pMenu->shadowDirection;
            sFeckMenu *pPrev;

            pPrev = FeckLibPrevMenu();
            if (pPrev && gFeckLibVar.menuFrac < 1.0f) {
                shadowDir = pPrev->shadowDirection + (pMenu->shadowDirection - pPrev->shadowDirection) * smoothMenuFrac;
            }

            x = state.height * sinf(shadowDir * 3.141592653589793 / 180.0);
            y = -state.height * cosf(shadowDir * 3.141592653589793 / 180.0);
        }
        FeckLibRenderMoveVerts(state.vert, x, y);
        COLOUR_R(state.colour) = 0;
        COLOUR_G(state.colour) = 0;
        COLOUR_B(state.colour) = 0;
        COLOUR_A(state.colour) /= 2;
        FeckLibRenderSpriteX(state.colour, state.pTexture, state.vert, bTiled, state.uOffset, state.vOffset);
        FeckLibRenderMoveVerts(state.vert, -x, -y);
        state.colour = colour;
    }

    FeckLibRenderSpriteX(state.colour, state.pTexture, state.vert, bTiled, state.uOffset, state.vOffset);
}

/*
================
FeckLibRenderText

Draws a text
================
*/
void FeckLibRenderText(sFeckObjectText *pText)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    f32 smoothRenderFrac;
    sFeckObjectTextState textState;

    smoothRenderFrac = (sinf((pText->objHead.renderFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;

    memcpy(&textState, &pText->state[(int) pText->objHead.state], sizeof(textState));

    FeckLibRenderLERPTextState(&textState, pText, smoothRenderFrac);

    MODULATE_COLOUR(textState.colour, pG->objectColour);

    FontSetColour(textState.colour);

    if (COLOUR_A(textState.colour) == 0) {
        return;
    }

    FeckLibRenderMoveVerts(textState.vert, pG->layerX, pG->layerY);

    FontSetResidentFont(pText->fontNum);
    FontSetZoom(textState.zoom / 100.0f);
    FontSetWidthScale(pText->widthScale / 100.0f);
    FontSetNonProportional(pText->bNonProportional > 0);
    FontSetHorizSpacing(pText->horizSpacing);
    FontSetVertSpacing(pText->vertSpacing);
    FontSetJustify(pText->horizJustify, pText->vertJustify);
    FontSetBox((int) textState.vert[0].x, (int) textState.vert[0].y, (int) textState.vert[3].x,
            (int) textState.vert[3].y);

    FontSetScissor(false);
    if (pText->bScissor) {
        FeckLibRenderSubScissor((int) textState.vert[0].x, (int) textState.vert[0].y, (int) textState.vert[3].x,
                (int) textState.vert[3].y);
    }

    // BUG: zoom is in percent, so this isn't true for a text of the normal size
    if (textState.zoom == 1.0f) {
        XTexFilter(X_FILTER_NEAREST, X_FILTER_NEAREST);
    }

    // the numbers from 100000 are texts of the project itself, for tests
    if (pText->translationNumber >= 100000) {
        u32 idx = pText->translationNumber - 100000;

        if (gFeckLibResVar.pFeckProject && gFeckLibResVar.pFeckProject->pDebugTextRes
                && idx < gFeckLibResVar.pFeckProject->pDebugTextRes->numStrings) {
            char *pMsg = gFeckLibResVar.pFeckProject->pDebugTextRes->pStrings[idx].text;

            if (pMsg) {
                FontUpdateScrollAsc(textState.scrollRate.x, textState.scrollRate.y, &pText->scrollOffset.x,
                        &pText->scrollOffset.y, pMsg);
                FontSetOffset(pText->scrollOffset.x, pText->scrollOffset.y);
                FontPrintAsc(textState.vert[0].x, textState.vert[0].y, true, pMsg);
            }
        }
    } else if (pText->translationNumber) {
        char *pMsg = StringTableGetString(pText->translationNumber);

        if (pMsg && *pMsg) {
            FontUpdateScrollAsc(textState.scrollRate.x, textState.scrollRate.y, &pText->scrollOffset.x,
                    &pText->scrollOffset.y, pMsg);
            FontSetOffset(pText->scrollOffset.x, pText->scrollOffset.y);
            FontPrintAsc(textState.vert[0].x, textState.vert[0].y, true, pMsg);
        } else {
            char msgBuf[256];

            sprintf(msgBuf, "Text %d Not Found", pText->translationNumber);
            FontUpdateScrollAsc(textState.scrollRate.x, textState.scrollRate.y, &pText->scrollOffset.x,
                    &pText->scrollOffset.y, msgBuf);
            FontSetOffset(pText->scrollOffset.x, pText->scrollOffset.y);
            FontPrintAsc(textState.vert[0].x, textState.vert[0].y, true, msgBuf);
        }
    }

    if (pText->bScissor) {
        XScissor(pG->left, pG->top, pG->right - pG->left, pG->bottom - pG->top);
    }

    if (textState.zoom == 1.0f) {
        XTexFilter(X_FILTER_BILINEAR, X_FILTER_BILINEAR);
    }
}

f32 gFeckFOV = 55.0f;

/*
================
FeckLibRenderAnim

Draws an animated model. The first time, it takes the addresses of its animations, skeletons and skins from their resources, which begin with them,
and starts the animation. pad1 is set from then on
================
*/
void FeckLibRenderAnim(sFeckObjectAnim *pAnim)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    sFeckObjectAnimState state;
    static sAnimOutput animOut;
    f32 smoothRenderFrac;

    smoothRenderFrac = (sinf((pAnim->objHead.renderFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;

    if (pAnim->pad1 == 0) {
        s32 i;

        pAnim->pad1 = 1;

        for (i = 0; i < pAnim->numAnims; i++) {
            pAnim->pAnims[i] = *(sAnim **) pAnim->pAnims[i];
        }
        for (i = 0; i < pAnim->numSkels; i++) {
            pAnim->pSkels[i] = *(sAnimSkel **) pAnim->pSkels[i];
        }
        for (i = 0; i < pAnim->numSkins; i++) {
            pAnim->pSkins[i] = *(sAnimSkin **) pAnim->pSkins[i];
        }

        AnimConstruct(&pAnim->animCtrl, pAnim->pAnims[pAnim->animNum], pAnim->pSkels[pAnim->skelNum]);
        AnimSetRate(&pAnim->animCtrl, 30.0f);
        pAnim->animCtrl.startTime = GetTimeMS();
    }

    pAnim->animCtrl.pAnim = pAnim->pAnims[pAnim->animNum];
    pAnim->animCtrl.pSkel = pAnim->pSkels[pAnim->skelNum];

    FeckLibRenderLERPAnimState(&state, pAnim, smoothRenderFrac);

    if (COLOUR_A(state.colour) == 0) {
        return;
    }

    XEnable(X_DEPTH_TEST);
    XDepthMask(true);

    XCullFace(X_CULL_DONTCARE);

    XMatrixMode(X_VIEW);
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XLoadIdentity();

    XProjection(gFeckFOV, (float) (pG->right - pG->left) / (pG->bottom - pG->top), 0.01f, 50000.0f);

    AnimOutputFrame(&animOut, &pAnim->animCtrl, GetTimeMS(), &state.origin, &state.rotMat, NULL, false);

    animOut.colourMod = state.colour;

    AnimRender(pAnim->pSkins[pAnim->skinNum], &animOut, NULL);

    XDrawOffset(0, 0);

    XDepthMask(false);
    XDisable(X_DEPTH_TEST);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);
}

/*
================
FeckLibRenderLERPModelStates

A model's state between two others
================
*/
void FeckLibRenderLERPModelStates(sFeckObjectModelState *pDstState, sFeckObjectModelState *pToState, sFeckObjectModelState *pFromState, f32 frac)
{
    sQtn qTo;
    sQtn qFrom;
    sQtn qDst;

    pDstState->origin.x = pFromState->origin.x + (pToState->origin.x - pFromState->origin.x) * frac;
    pDstState->origin.y = pFromState->origin.y + (pToState->origin.y - pFromState->origin.y) * frac;
    pDstState->origin.z = pFromState->origin.z + (pToState->origin.z - pFromState->origin.z) * frac;

    Qtn_FromMat(&qTo, &pToState->rotMat);
    Qtn_FromMat(&qFrom, &pFromState->rotMat);
    Qtn_Slerp(&qDst, &qFrom, &qTo, frac);
    Qtn_ToMat(&pDstState->rotMat, &qDst);
}

/*
================
FeckLibRenderLERPModelState

The state in which a model is drawn, between its old and its new one
================
*/
void FeckLibRenderLERPModelState(sFeckObjectModelState *pDstState, sFeckObjectModel *pModel, f32 renderFrac)
{
    f32 frac;

    if (renderFrac == 0.0f) {
        memcpy(pDstState, &pModel->state[(int) pModel->objHead.prevState], sizeof(*pDstState));
    } else {
        if (renderFrac >= 1.0f) {
            memcpy(pDstState, &pModel->state[(int) pModel->objHead.state], sizeof(*pDstState));
        } else {
            sFeckObjectModelState *pStateFrom;
            sFeckObjectModelState *pStateTo;

            pStateFrom = &pModel->state[(int) pModel->objHead.prevState];
            pStateTo = &pModel->state[(int) pModel->objHead.state];

            frac = renderFrac;
            FeckLibRenderLERPModelStates(pDstState, pStateTo, pStateFrom, frac);
        }
    }
}

/*
================
FeckLibRenderModel

Draws a model of up to two parts, with lights of its own. It turns in all menus but 16
================
*/
void FeckLibRenderModel(sFeckObjectModel *pModel)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    sFeckObjectModelState state;
    f32 smoothRenderFrac = (sinf((pModel->objHead.renderFrac * 180.0f - 90.0f) * ONE_DEGREE) + 1.0f) / 2.0f;
    sXMD *pModelData[2] = { 0 };
    static f32 rotateAllObjects = 0.0f;
    static f32 rotateAllObjectsSpeed = 0.4f;

    // each resource begins with the address of its model
    if (pModel->pModelData[0]) {
        pModelData[0] = *(sXMD **) pModel->pModelData[0];
    }
    if (pModel->pModelData[1]) {
        pModelData[1] = *(sXMD **) pModel->pModelData[1];
    }
    if (!pModel->pModelData[0]) {
        return;
    }

    FeckLibRenderLERPModelState(&state, pModel, smoothRenderFrac);

    XEnable(X_DEPTH_TEST);
    XDepthMask(true);

    XProjection(gFeckFOV, (float) (pG->right - pG->left) / (pG->bottom - pG->top), feckZNear, 1000.0f);
    XMatrixMode(X_VIEW);
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XLoadIdentity();

    XBlendFunc(0, X_BLEND_NONE);
    XDisable(X_BLEND);

    XEnable(X_LIGHTING);
    XLightingMode(X_LIGHT_DIRECTIONAL);

    XLight(X_LIGHT_AMBIENT, 10000.0f, 1.0f, 1.0f, 1.0f, 30, 30, 30);
    XEnable(X_LIGHT_0);
    XLight(X_LIGHT0, 10000.0f, 0.0f, -0.3f, 0.6f, 220, 220, 220);
    XEnable(X_LIGHT_1);
    XLight(X_LIGHT1, 10000.0f, 0.0f, -0.8f, -0.2f, 170, 170, 170);
    XEnable(X_LIGHT_2);
    // BUG: this sets the second light once more, not the third
    XLight(X_LIGHT1, 10000.0f, 0.4f, -0.5f, 0.2f, 140, 140, 140);

    XPushMatrix();

    XTranslate(state.origin.x, state.origin.y, state.origin.z);
    XMultMatrix33(&state.rotMat);

    if (gFeckLibVar.currentMenu != 16) {
        XRotate(rotateAllObjects, 0.0f, 1.0f, 0.0f);
        rotateAllObjects += rotateAllObjectsSpeed;
    }

    if (pModel->pModelData[0]) {
        XRenderObject(pModelData[0]);
    }
    if (pModel->pModelData[1]) {
        XRenderObject(pModelData[1]);
    }
    XPopMatrix();

    XDisable(X_LIGHTING);

    XDrawOffset(0, 0);

    XDepthMask(false);
    XDisable(X_DEPTH_TEST);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);
}

u32 gTVColour = 0xA8B8B8FF;
f32 fake_left = 15.0f;
f32 fake_right = 625.0f;
f32 fake_top = 15.0f;
f32 fake_bottom = 450.0f;

/*
================
FeckLibRenderDemoFakeTV

Draws a television round the picture
================
*/
void FeckLibRenderDemoFakeTV(void)
{
    if (gppTVTextures) {
        sXTexture *pXTX;
        sVec2 verts[4];
        u32 colour;

        colour = gTVColour;

        pXTX = *gppTVTextures;
        verts[0].x = fake_left;
        verts[0].y = gFeckLibResVar.pFeckProject->m_altY;
        verts[1].x = gFeckLibResVar.pFeckProject->m_altX;
        verts[1].y = gFeckLibResVar.pFeckProject->m_altY;
        verts[2].x = fake_left;
        verts[2].y = gFeckLibResVar.pFeckProject->m_altY2;
        verts[3].x = gFeckLibResVar.pFeckProject->m_altX;
        verts[3].y = gFeckLibResVar.pFeckProject->m_altY2;
        FeckLibRenderSpriteX(colour, (sFeckTexture *) pXTX, verts, false, 0.0f, 0.0f);

        pXTX = gppTVTextures[1];
        verts[0].x = fake_left;
        verts[0].y = fake_top;
        verts[1].x = fake_right;
        verts[1].y = fake_top;
        verts[2].x = fake_left;
        verts[2].y = gFeckLibResVar.pFeckProject->m_altY;
        verts[3].x = fake_right;
        verts[3].y = gFeckLibResVar.pFeckProject->m_altY;
        FeckLibRenderSpriteX(colour, (sFeckTexture *) pXTX, verts, false, 0.0f, 0.0f);

        pXTX = gppTVTextures[2];
        verts[0].x = gFeckLibResVar.pFeckProject->m_altX2;
        verts[0].y = gFeckLibResVar.pFeckProject->m_altY;
        verts[1].x = fake_right;
        verts[1].y = gFeckLibResVar.pFeckProject->m_altY;
        verts[2].x = gFeckLibResVar.pFeckProject->m_altX2;
        verts[2].y = gFeckLibResVar.pFeckProject->m_altY2;
        verts[3].x = fake_right;
        verts[3].y = gFeckLibResVar.pFeckProject->m_altY2;
        FeckLibRenderSpriteX(colour, (sFeckTexture *) pXTX, verts, false, 0.0f, 0.0f);

        pXTX = gppTVTextures[3];
        verts[0].x = fake_left;
        verts[0].y = gFeckLibResVar.pFeckProject->m_altY2;
        verts[1].x = fake_right;
        verts[1].y = gFeckLibResVar.pFeckProject->m_altY2;
        verts[2].x = fake_left;
        verts[2].y = fake_bottom;
        verts[3].x = fake_right;
        verts[3].y = fake_bottom;
        FeckLibRenderSpriteX(colour, (sFeckTexture *) pXTX, verts, false, 0.0f, 0.0f);
    }
}

/*
================
FeckLibRenderObjects

Draws a list of objects
================
*/
void FeckLibRenderObjects(sFeckObject *pObj)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;

    while (pObj) {
        bool bGreyedOutObject = false;

        if (pObj->objectFlags & 0x800) {
            bGreyedOutObject = true;
            ((sFeckColourARGB *) &pG->objectColour)->r >>= 1;
            ((sFeckColourARGB *) &pG->objectColour)->g >>= 1;
            ((sFeckColourARGB *) &pG->objectColour)->b >>= 1;
        }

        switch (pObj->type) {
        case FECK_OBJ_TYPE_LAYER:
            FeckLibRenderLayer((sFeckObjectLayer *) pObj);
            break;
        case FECK_OBJ_TYPE_SPRITE:
            FeckLibRenderSprite((sFeckObjectSprite *) pObj);
            break;
        case FECK_OBJ_TYPE_ANIM:
            FeckLibRenderAnim((sFeckObjectAnim *) pObj);
            break;
        case FECK_OBJ_TYPE_MODEL:
            FeckLibRenderModel((sFeckObjectModel *) pObj);
            break;
        case FECK_OBJ_TYPE_TEXT:
            FeckLibRenderText((sFeckObjectText *) pObj);
            break;
        default:
            break;
        }
        if (bGreyedOutObject) {
            ((sFeckColourARGB *) &pG->objectColour)->r *= 2;
            ((sFeckColourARGB *) &pG->objectColour)->g *= 2;
            ((sFeckColourARGB *) &pG->objectColour)->b *= 2;
        }

        FeckLibProcessObjectScripts(pObj, FECKLIB_EVENT_PER_FRAME_POST_DISPLAY);

        pObj = pObj->pNext;
    }
}

/*
================
FeckLibRenderSetGlobalMenuColour

Sets the colour of the menus to white
================
*/
void FeckLibRenderSetGlobalMenuColour(void)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;

    pG->menuColour = 0xFFFFFFFF;
}

/*
================
FeckLibRender

Draws the menu
================
*/
void FeckLibRender(void)
{
    sFeckLibRenderClass *pG = &gFeckLibRenderVar;
    sFeckMenu *pMenu;
    sFeckObject *pObj;
    bool bRenderedDemoTV;
    bool bDakarFade;

    bRenderedDemoTV = false;
    bDakarFade = false;

    pMenu = FeckLibCurrentMenu();
    if (!pMenu) {
        return;
    }

    XDrawOffset(0, 0);

    FeckLibRenderSetGlobalMenuColour();

    pG->renderWidth = 640.0f;
    pG->renderHeight = XGetInteger(X_INTEGER_HEIGHT);

    XTexFilter(X_FILTER_BILINEAR, X_FILTER_BILINEAR);

    XDepthMask(false);
    XDisable(X_DEPTH_TEST);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);

    pObj = pMenu->pLayerLst;
    while (pObj) {
        pG->objectColour = pG->menuColour;

        // the layers that come after the logos or the lines fade with the menu
        if (bDakarFade) {
            f32 alpha;

            alpha = gFeckLibVar.menuFrac > 1.0f ? 255.0f : gFeckLibVar.menuFrac * 255.0f;
            pG->objectColour = ((int) alpha << 24) + 0xFFFFFF;
        }

        if (!strncmp(pObj->name, "logos", 5) || !strncmp(pObj->name, "back lines", 10)) {
            bDakarFade = true;
        }

        if (!bRenderedDemoTV && gFeckLibVar.currentMenu != 35
                && FeckLibGetVerts(pObj, -1)->x == gFeckLibResVar.pFeckProject->m_altX) {
            FeckLibRenderDemoFakeTV();
            bRenderedDemoTV = true;
        }

        FeckLibRenderLayer((sFeckObjectLayer *) pObj);
        pObj = pObj->pNext;
    }
}

/*
================
FeckLibRenderPropagate

Finds for each object of the menu the one with the same tag in the menu before, from which it changes to its own state
================
*/
void FeckLibRenderPropagate(void)
{
    sFeckMenu *pCurr = FeckLibCurrentMenu();

    if (pCurr) {
        sFeckMenu *pPrev = FeckLibPrevMenu();

        if (pPrev) {
            sFeckObjectLayer *pL = (sFeckObjectLayer *) pCurr->pLayerLst;

            while (pL) {
                sFeckObject *pObj;

                pL->objHead.pFadeObject = FeckLibGetObjectMenuTag(pPrev, pL->objHead.tag);

                pObj = pL->pObjectLst;
                while (pObj) {
                    pObj->pFadeObject = FeckLibGetObjectMenuTag(pPrev, pObj->tag);

                    pObj = pObj->pNext;
                }

                pL = (sFeckObjectLayer *) pL->objHead.pNext;
            }
        }
    }
}
