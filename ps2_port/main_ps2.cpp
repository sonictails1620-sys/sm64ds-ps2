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
    FILE* PS2_FS_OpenByPath(const char* nds_path);
    void PS2_GFX_Init(void);
    void PS2_GFX_BeginFrame(u8 r, u8 g, u8 b);
    void PS2_GFX_DrawTri3D(float x1, float y1, float z1,
                           float x2, float y2, float z2,
                           float x3, float y3, float z3,
                           u8 r, u8 g, u8 b);
    void PS2_GFX_EndFrame(void);
    void PS2_PAD_Init(void);
    void PS2_PAD_ReadStick(float *rx, float *ry, u32 *btns);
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
    long romSampleSize = 0;

    if (romfsReady) {
        FILE* f = PS2_FS_OpenByPath("BUILDTIME");
        if (f) {
            fseek(f, 0, SEEK_END);
            romSampleSize = ftell(f);
            fclose(f);
        }
    }

    float angleY = 0.0f;
    float camZ = 4.5f;

    while (1) {
        float sx, sy;
        u32 btns;
        PS2_PAD_ReadStick(&sx, &sy, &btns);

        angleY += 0.025f + sx * 0.06f;
        camZ += sy * 0.08f;
        if (camZ < 2.2f) camZ = 2.2f;
        if (camZ > 9.0f) camZ = 9.0f;

        // Cielo azul SM64DS si encontro sm64ds/ en USB/MX4SIO; naranja si falta la carpeta
        if (romfsReady && romSampleSize > 0) {
            PS2_GFX_BeginFrame(0x38, 0x98, 0xFF);
        } else {
            PS2_GFX_BeginFrame(0xB0, 0x30, 0x20);
        }

        // Estrella 3D rotatoria en gsKit (controlable con Stick Izquierdo)
        float c = cosf(angleY);
        float s = sinf(angleY);

        float topX = 0.0f, topY = 1.2f, topZ = camZ;
        float botX = 0.0f, botY = -1.2f, botZ = camZ;

        float p1x = -1.0f * c, p1y = 0.0f, p1z = camZ - 1.0f * s;
        float p2x =  1.0f * c, p2y = 0.0f, p2z = camZ + 1.0f * s;
        float p3x =  1.0f * s, p3y = 0.0f, p3z = camZ - 1.0f * c;
        float p4x = -1.0f * s, p4y = 0.0f, p4z = camZ + 1.0f * c;

        PS2_GFX_DrawTri3D(topX, topY, topZ, p1x, p1y, p1z, p3x, p3y, p3z, 0xFF, 0xD8, 0x00);
        PS2_GFX_DrawTri3D(topX, topY, topZ, p3x, p3y, p3z, p2x, p2y, p2z, 0xFF, 0xB8, 0x00);
        PS2_GFX_DrawTri3D(topX, topY, topZ, p2x, p2y, p2z, p4x, p4y, p4z, 0xFF, 0xE8, 0x40);
        PS2_GFX_DrawTri3D(topX, topY, topZ, p4x, p4y, p4z, p1x, p1y, p1z, 0xE6, 0xA0, 0x00);

        PS2_GFX_DrawTri3D(botX, botY, botZ, p3x, p3y, p3z, p1x, p1y, p1z, 0xCC, 0x88, 0x00);
        PS2_GFX_DrawTri3D(botX, botY, botZ, p2x, p2y, p2z, p3x, p3y, p3z, 0xB8, 0x74, 0x00);
        PS2_GFX_DrawTri3D(botX, botY, botZ, p4x, p4y, p4z, p2x, p2y, p2z, 0xE0, 0x9E, 0x00);
        PS2_GFX_DrawTri3D(botX, botY, botZ, p1x, p1y, p1z, p4x, p4y, p4z, 0xAA, 0x68, 0x00);

        PS2_GFX_EndFrame();
    }
    return 0;
}
