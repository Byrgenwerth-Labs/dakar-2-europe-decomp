// xdma_ps2.c -- the two DMA lists of a frame, and their swap (PS2)

#include "common.h"
#include "xdma_ps2.inl"
#include "maths/inc/vecmat.h"

s32 gXDmaChannelTags[3] = { 8192, 65536, 8192 };
s32 gXMaxChannelTags[3] = { 0 };
u32 gXDMADisablePath3[4] = { 0x70000000, 0, 0x6008000 };
u32 gXDMAEnablePath3[4] = { 0x6000000 };
u32 gXDMAFlushA[4] = { 0x13000000 };

/*
================
XDMAInit

Gets the memory for the lists, two for each channel
================
*/
s32 XDMAInit(void)
{
    sXClass *pXClass = &gXClass;
    eXDmaChannel channel;

    for (channel = X_GIF; channel < X_DMA_NUM_CHANNELS; channel++) {
        pXClass->dmaControl[channel].pDMATags[0] = NULL;
        pXClass->dmaControl[channel].pDMATags[1] = NULL;
        MemBlockAllocLoAlign((memHandle *) &pXClass->dmaControl[channel], gXDmaChannelTags[channel] * 16, 64);
        MemBlockAllocLoAlign((memHandle *) &pXClass->dmaControl[channel].pDMATags[1],
                gXDmaChannelTags[channel] * 16, 64);
        // BUG: the first should be pDMATags[0]
        if (!pXClass->dmaControl[channel].pDMATags[1] || !pXClass->dmaControl[channel].pDMATags[1]) {
            return 0;
        }
        memset(pXClass->dmaControl[channel].pDMATags[0], 0, gXDmaChannelTags[channel] * 16);
        memset(pXClass->dmaControl[channel].pDMATags[1], 0, gXDmaChannelTags[channel] * 16);

        pXClass->dmaControl[channel].pDMAPrepTag = pXClass->dmaControl[channel].pDMATags[0];
        pXClass->dmaControl[channel].pDMASendTag = pXClass->dmaControl[channel].pDMATags[1];
        pXClass->dmaControl[channel].pDMACurrTag = pXClass->dmaControl[channel].pDMAPrepTag;
    }

    pXClass->currProg = 0;

    *GIF_MODE &= ~4;    // no pauses in PATH3 for the other paths

    return 1;
}

/*
================
XDMATerm

Frees it
================
*/
void XDMATerm(void)
{
    sXClass *pXClass = &gXClass;
    eXDmaChannel channel;

    sceGsSyncPath(0, 0);

    for (channel = X_GIF; channel < X_DMA_NUM_CHANNELS; channel++) {
        MemBlockFree((memHandle *) &pXClass->dmaControl[channel]);
        MemBlockFree((memHandle *) &pXClass->dmaControl[channel].pDMATags[1]);
    }
}

/*
================
XDMASwapBuffers

Ends the lists of this frame, sends them, and takes the others for the next frame
================
*/
void XDMASwapBuffers(void)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;
    eXDmaChannel channel;
    s32 send;

    sceGsSyncPath(0, 0);

    if (pXClass->texUsePath3) {
        XDMAVIF1DisablePath3();
        sceGsSyncPath(0, 0);

        XDMAAddRef(X_VIF1, gXDMAEnablePath3, 1);
    }

    FlushCache(WRITEBACK_DCACHE);

    for (channel = X_GIF; channel < X_DMA_NUM_CHANNELS; channel++) {
        pTag = pXClass->dmaControl[channel].pDMACurrTag;

        pTag->id = 0x70;    // end
        pTag->mark = 0;
        pTag->pNext = NULL;
        pTag->qwc = 0;
        if (channel == X_GIF) {
            pTag->vif[0] = 0;
        } else {
            pTag->vif[0] = 0x11000000;    // wait for VU1 and the GS
        }
        pTag->vif[1] = 0;

        send = pXClass->dmaControl[channel].pDMACurrTag != pXClass->dmaControl[channel].pDMAPrepTag;

        pXClass->dmaControl[channel].pDMACurrTag = pXClass->dmaControl[channel].pDMASendTag;
        pXClass->dmaControl[channel].pDMASendTag = pXClass->dmaControl[channel].pDMAPrepTag;
        pXClass->dmaControl[channel].pDMAPrepTag = pXClass->dmaControl[channel].pDMACurrTag;

        if (send) {
            XDMASendData(channel);
        }
    }

    pXClass->numObjects = 0;
}
