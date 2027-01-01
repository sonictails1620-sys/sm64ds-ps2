#include <tamtypes.h>
#include <kernel.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static char padBuf[256] __attribute__((aligned(64)));
static GSGLOBAL *gsGlobal = NULL;

extern "C" void PS2_GFX_Init(void) {
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsGlobal = gsKit_init_global();
    gsGlobal->PSM = GS_PSM_CT24;
    gsGlobal->PSMZ = GS_PSMZ_16S;
    gsGlobal->DoubleBuffering = GS_SETTING_ON;
    gsGlobal->ZBuffering = GS_SETTING_ON;

    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_ONESHOT);
}

extern "C" void PS2_GFX_BeginFrame(u8 r, u8 g, u8 b) {
    if (!gsGlobal) return;
    gsKit_clear(gsGlobal, GS_SETREG_RGBAQ(r, g, b, 0x80, 0x00));
}

extern "C" void PS2_GFX_DrawTri3D(float x1, float y1, float z1,
                                  float x2, float y2, float z2,
                                  float x3, float y3, float z3,
                                  u8 r, u8 g, u8 b) {
    if (!gsGlobal || z1 <= 0.5f || z2 <= 0.5f || z3 <= 0.5f) return;
    float fov = 340.0f;
    int sx1 = (int)(320.0f + (x1 * fov) / z1);
    int sy1 = (int)(224.0f - (y1 * fov) / z1);
    int sx2 = (int)(320.0f + (x2 * fov) / z2);
    int sy2 = (int)(224.0f - (y2 * fov) / z2);
    int sx3 = (int)(320.0f + (x3 * fov) / z3);
    int sy3 = (int)(224.0f - (y3 * fov) / z3);

    u64 col = GS_SETREG_RGBAQ(r, g, b, 0x80, 0x00);
    gsKit_prim_triangle(gsGlobal, sx1, sy1, sx2, sy2, sx3, sy3, 1, col);
}

extern "C" void PS2_GFX_EndFrame(void) {
    if (!gsGlobal) return;
    gsKit_queue_exec(gsGlobal);
    gsKit_sync_flip(gsGlobal);
}

extern "C" void PS2_PAD_Init(void) {
    padInit(0);
    padPortOpen(0, 0, padBuf);
}

extern "C" void PS2_PAD_ReadStick(float *rx, float *ry, u32 *btns) {
    struct padButtonStatus buttons;
    *rx = 0.0f;
    *ry = 0.0f;
    *btns = 0;

    int state = padGetState(0, 0);
    if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) {
        if (padRead(0, 0, &buttons) != 0) {
            *btns = 0xffff ^ buttons.btns;
            float lx = ((int)buttons.ljoy_h - 128) / 128.0f;
            float ly = ((int)buttons.ljoy_v - 128) / 128.0f;
            if (fabsf(lx) > 0.2f) *rx = lx;
            if (fabsf(ly) > 0.2f) *ry = ly;
        }
    }
}
