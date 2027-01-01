#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <libpad.h>
#include <math.h>
#include <stdio.h>
#include <unistd.h>

extern "C" {
    bool PS2_FS_Init(void);
    void PS2_GFX_Init(void);
    void PS2_GFX_BeginFrame(u8 r, u8 g, u8 b);
    void PS2_GFX_EndFrame(void);
    void PS2_PAD_Init(void);
    void PS2_PAD_ReadStick(float *rx, float *ry, u32 *btns);
    int  PS2_BMD_Load(const char* nds_path);
    void PS2_BMD_Render(float angleY, float camY, float camZ);
}

void init_ps2_iop(void) {
    SifInitRpc(0);
    while (!SifIopReset("", 0)) {};
    while (!SifIopSync()) {};
    SifInitRpc(0);

    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();

    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    SifLoadModule("rom0:USBD", 0, NULL);
    SifLoadModule("rom0:USBHDFSD", 0, NULL);
    sleep(2);
}

int main(int argc, char *argv[]) {
    init_ps2_iop();
    PS2_PAD_Init();
    PS2_GFX_Init();

    bool romfsReady = PS2_FS_Init();
    int loadedTris = 0;

    if (romfsReady) {
        loadedTris = PS2_BMD_Load("MG/mario_model_mg.bmd");
        if (loadedTris == 0) {
            loadedTris = PS2_BMD_Load("data/DSMT/face_demo_mariostar.bmd");
        }
    }

    float angleY = 0.0f;
    float camY = 0.5f;
    float camZ = 3.5f;

    while (1) {
        float sx, sy;
        u32 btns;
        PS2_PAD_ReadStick(&sx, &sy, &btns);

        angleY += 0.02f + sx * 0.06f;
        camZ += sy * 0.08f;
        if (camZ < 1.2f) camZ = 1.2f;
        if (camZ > 15.0f) camZ = 15.0f;

        if (loadedTris > 0) {
            PS2_GFX_BeginFrame(0x38, 0x98, 0xFF); // Cielo azul: modelo BMD real cargado
            PS2_BMD_Render(angleY, camY, camZ);
        } else if (romfsReady) {
            PS2_GFX_BeginFrame(0x20, 0xA0, 0x50); // Verde: carpeta sm64ds detectada
        } else {
            PS2_GFX_BeginFrame(0xB0, 0x30, 0x20); // Rojo: falta carpeta sm64ds/ en USB/MX4SIO
        }

        PS2_GFX_EndFrame();
    }
    return 0;
}
