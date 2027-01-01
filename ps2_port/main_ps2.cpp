#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <debug.h>
#include <stdio.h>
#include <unistd.h>

extern "C" {
    bool PS2_FS_Init(void);
    const char* PS2_FS_GetBasePath(void);
    FILE* PS2_FS_OpenByPath(const char* nds_path);
}

void init_ps2_iop(void) {
    SifInitRpc(0);
    while (!SifIopReset("", 0)) {};
    while (!SifIopSync()) {};
    SifInitRpc(0);

    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();

    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    SifLoadModule("rom0:USBD", 0, NULL);
    SifLoadModule("rom0:USBHDFSD", 0, NULL);
    sleep(2);
}

int main(int argc, char *argv[]) {
    init_ps2_iop();
    init_scr();

    scr_printf("========================================\n");
    scr_printf("  SM64DS NATIVE PORT - PS2 BOOTLOADER   \n");
    scr_printf("========================================\n\n");
    scr_printf("[IOP] Modulos USB/MX4SIO cargados.\n");
    scr_printf("[FS]  Buscando carpeta sm64ds/ en mass0/mass1/host...\n");

    if (PS2_FS_Init()) {
        scr_printf("[OK]  Recursos encontrados en: %s\n", PS2_FS_GetBasePath());
        FILE* f = PS2_FS_OpenByPath("BUILDTIME");
        if (f) {
            char buf[64] = {0};
            fread(buf, 1, sizeof(buf) - 1, f);
            fclose(f);
            scr_printf("[ROM] BUILDTIME original: %s\n", buf);
        }
    } else {
        scr_printf("[ERR] No se encontro sm64ds/BUILDTIME.\n");
        scr_printf("      Copia el contenido de romfs/ a mass0:/sm64ds/\n");
    }

    while (1) {
        sleep(1);
    }
    return 0;
}
