// xsimple_ps2.inl -- draws a few vertices, one call for each

#ifndef XSIMPLE_PS2_INL
#define XSIMPLE_PS2_INL

/*
================
XBegin

Starts to draw single vertices
================
*/
static inline void XBegin(eXPrimitive prim)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;
    s32 i;

    pXSimple->VertexData.colour = 0xFFFFFFFF;
    pXSimple->VertexData.normal.x = 0.0f;
    pXSimple->VertexData.normal.y = 1.0f;
    pXSimple->VertexData.normal.z = 0.0f;
    pXSimple->VertexData.pos.x = 0.0f;
    pXSimple->VertexData.pos.y = 0.0f;
    pXSimple->VertexData.pos.z = 0.0f;
    for (i = 0; i < 4; i++) {
        pXSimple->VertexData.texcoord[i].x = 0.0f;
        pXSimple->VertexData.texcoord[i].y = 0.0f;
    }
    pXSimple->VertexData.edgeFlag = 0;

    pXSimple->mode = 1;
    pXSimple->prim = prim;
    pXSimple->index = 0;
}

/*
================
XColor

Sets the colour for the vertices that follow
================
*/
static inline void XColor(u8 r, u8 g, u8 b, u8 a)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    pXSimple->VertexData.colour = r | (g << 8) | (b << 16) | (a << 24);
}

/*
================
XVertex

Adds a vertex
================
*/
static inline void XVertex(f32 x, f32 y, f32 z)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    if (pXSimple->index >= 64) {
        XSimpleFlush();
    }

    pXSimple->VertexData.pos.x = x;
    pXSimple->VertexData.pos.y = y;
    pXSimple->VertexData.pos.z = z;

    pXSimple->VertexList[pXSimple->index] = pXSimple->VertexData;
    pXSimple->index++;
}

/*
================
XEnd

Draws what is left
================
*/
static inline void XEnd(void)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    if (pXSimple->index > 0) {
        XSimpleFlush();
    }

    pXSimple->mode = 0;
}

#endif
