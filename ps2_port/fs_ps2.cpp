#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "file_table.h"

static int fs_mode = 0; // 0 = ninguno, 1 = cdfs uppercase ;1, 2 = cdfs lowercase ;1, 3 = mass0

static void to_upper_copy(char* dst, const char* src, size_t max_len) {
    size_t i = 0;
    for (; src[i] && i + 1 < max_len; i++) {
        dst[i] = (char)toupper((unsigned char)src[i]);
    }
    dst[i] = '\0';
}

extern "C" bool PS2_FS_Init(void) {
    FILE* f = fopen("cdfs:/SM64DS/BUILDTIME;1", "rb");
    if (f) { fclose(f); fs_mode = 1; return true; }

    f = fopen("cdfs:/sm64ds/BUILDTIME;1", "rb");
    if (f) { fclose(f); fs_mode = 2; return true; }

    f = fopen("mass0:/sm64ds/BUILDTIME", "rb");
    if (f) { fclose(f); fs_mode = 3; return true; }

    return false;
}

extern "C" FILE* PS2_FS_OpenByPath(const char* nds_path) {
    if (!nds_path || fs_mode == 0) return NULL;
    const char* clean = (nds_path[0] == '/') ? nds_path + 1 : nds_path;
    char full_path[256];

    if (fs_mode == 1) {
        char up[192];
        to_upper_copy(up, clean, sizeof(up));
        snprintf(full_path, sizeof(full_path), "cdfs:/SM64DS/%s;1", up);
    } else if (fs_mode == 2) {
        snprintf(full_path, sizeof(full_path), "cdfs:/sm64ds/%s;1", clean);
    } else {
        snprintf(full_path, sizeof(full_path), "mass0:/sm64ds/%s", clean);
    }
    return fopen(full_path, "rb");
}

extern "C" FILE* PS2_FS_OpenByID(int file_id) {
    if (file_id < 0 || file_id >= NDS_FILE_COUNT) return NULL;
    if (NDS_FILE_PATHS[file_id][0] == '\0') return NULL;
    return PS2_FS_OpenByPath(NDS_FILE_PATHS[file_id]);
}
