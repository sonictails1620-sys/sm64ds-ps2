#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "file_table.h"

static const char* BASE_PATHS[] = {
    "cdfs:/sm64ds/",
    "cdfs:/SM64DS/",
    "mass0:/sm64ds/",
    "mass1:/sm64ds/",
    "host:sm64ds/"
};

static char resolved_base[64] = "";

extern "C" bool PS2_FS_Init(void) {
    char test_path[256];
    for (int i = 0; i < 5; i++) {
        snprintf(test_path, sizeof(test_path), "%sBUILDTIME", BASE_PATHS[i]);
        FILE* f = fopen(test_path, "rb");
        if (f) {
            fclose(f);
            strcpy(resolved_base, BASE_PATHS[i]);
            return true;
        }
    }
    return false;
}

extern "C" const char* PS2_FS_GetBasePath(void) {
    return resolved_base;
}

extern "C" FILE* PS2_FS_OpenByPath(const char* nds_path) {
    if (!nds_path || resolved_base[0] == '\0') return NULL;
    const char* clean = (nds_path[0] == '/') ? nds_path + 1 : nds_path;
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", resolved_base, clean);
    return fopen(full_path, "rb");
}

extern "C" FILE* PS2_FS_OpenByID(int file_id) {
    if (file_id < 0 || file_id >= NDS_FILE_COUNT) return NULL;
    if (NDS_FILE_PATHS[file_id][0] == '\0') return NULL;
    return PS2_FS_OpenByPath(NDS_FILE_PATHS[file_id]);
}
