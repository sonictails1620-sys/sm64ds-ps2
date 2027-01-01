#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libcdvd.h>
#include <libpad.h>
#include <math.h>
#include <stdio.h>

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

int main(int argc, char *argv[]) {
    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);

    PS2_PAD_Init();
    PS2_GFX_Init();

    // Pantalla azul oscuro inicial para confirmar que video arranco al instante
    PS2_GFX_BeginFrame(0x10, 0x20, 0x50);
    PS2_GFX_EndFrame();

    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdDVDVV);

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
            PS2_GFX_BeginFrame(0x38, 0x98, 0xFF);
            PS2_BMD_Render(angleY, camY, camZ);
        } else if (romfsReady) {
            PS2_GFX_BeginFrame(0x20, 0xA0, 0x50);
        } else {
            PS2_GFX_BeginFrame(0xB0, 0x30, 0x20);
        }

        PS2_GFX_EndFrame();
    }
    return 0;
}
