#include <tamtypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

extern "C" {
    FILE* PS2_FS_OpenByPath(const char* nds_path);
    void PS2_GFX_DrawTri3D(float x1, float y1, float z1,
                           float x2, float y2, float z2,
                           float x3, float y3, float z3,
                           u8 r, u8 g, u8 b);
}

struct Vtx3D {
    float x, y, z;
    u8 r, g, b;
};

struct Tri3D {
    Vtx3D v[3];
};

static Tri3D* meshTris = NULL;
static int meshTriCount = 0;
static int meshTriCap = 0;

static void add_tri(Vtx3D a, Vtx3D b, Vtx3D c) {
    if (meshTriCount >= meshTriCap) {
        meshTriCap = (meshTriCap == 0) ? 1024 : meshTriCap * 2;
        meshTris = (Tri3D*)realloc(meshTris, meshTriCap * sizeof(Tri3D));
    }
    if (meshTris) {
        meshTris[meshTriCount].v[0] = a;
        meshTris[meshTriCount].v[1] = b;
        meshTris[meshTriCount].v[2] = c;
        meshTriCount++;
    }
}

static int cmd_param_count(u8 cmd) {
    switch (cmd) {
        case 0x00: case 0x11: case 0x15: case 0x41: return 0; // NOP, PUSH_MTX, IDENTITY, END
        case 0x10: case 0x12: case 0x13: case 0x14: // MTX_MODE, POP, STORE, RESTORE
        case 0x20: case 0x21: case 0x22: // COLOR, NORMAL, TEXCOORD
        case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: // VTX_10, XY, XZ, YZ, DIFF
        case 0x29: case 0x2A: case 0x2B: // POLYGON_ATTR, TEXIMAGE_PARAM, PLTT_BASE
        case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: // DIF_AMB, SPE_EMI, LIGHT_VEC, LIGHT_COL, SHININESS
        case 0x40: case 0x50: case 0x60: case 0x70: case 0x71: case 0x72: return 1; // BEGIN, SWAP_BUFFERS, VIEWPORT, BOX_TEST, POS_TEST, VEC_TEST
        case 0x23: return 2; // VTX_16
        case 0x1B: case 0x1C: return 3; // SCALE, TRANS
        case 0x18: case 0x1A: return 9; // MULT_3x3, LOAD_3x3
        case 0x17: case 0x19: return 12; // MULT_4x3, LOAD_4x3
        case 0x16: return 16; // LOAD_4x4
        default: return 0;
    }
}

static void parse_gx_dl(const u8* dl, u32 size, float scale) {
    u32 pos = 0;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    u8 cr = 0xE6, cg = 0x20, cb = 0x20;
    int primType = -1;
    Vtx3D vbuf[4];
    int vcount = 0;

    while (pos + 4 <= size) {
        u8 cmds[4] = { dl[pos], dl[pos + 1], dl[pos + 2], dl[pos + 3] };
        pos += 4;

        for (int c = 0; c < 4; c++) {
            u8 cmd = cmds[c];
            int pcnt = cmd_param_count(cmd);
            if (pos + (u32)(pcnt * 4) > size) return;

            const u32* params = (const u32*)(dl + pos);
            pos += pcnt * 4;

            if (cmd == 0x40) { // GX_BEGIN
                primType = params[0] & 3;
                vcount = 0;
            } else if (cmd == 0x41) { // GX_END
                primType = -1;
                vcount = 0;
            } else if (cmd == 0x20) { // GX_COLOR (RGB555)
                u16 rgb = params[0] & 0x7FFF;
                cr = ((rgb & 0x1F) * 255) / 31;
                cg = (((rgb >> 5) & 0x1F) * 255) / 31;
                cb = (((rgb >> 10) & 0x1F) * 255) / 31;
            } else if (cmd == 0x23 || cmd == 0x24 || (cmd >= 0x25 && cmd <= 0x28)) {
                if (cmd == 0x23) { // VTX_16
                    s16 x = (s16)(params[0] & 0xFFFF);
                    s16 y = (s16)((params[0] >> 16) & 0xFFFF);
                    s16 z = (s16)(params[1] & 0xFFFF);
                    vx = (x / 4096.0f) * scale;
                    vy = (y / 4096.0f) * scale;
                    vz = (z / 4096.0f) * scale;
                } else if (cmd == 0x24) { // VTX_10
                    s32 x = ((s32)(params[0] << 22)) >> 22;
                    s32 y = ((s32)(params[0] << 12)) >> 22;
                    s32 z = ((s32)(params[0] << 2)) >> 22;
                    vx = (x / 64.0f) * scale;
                    vy = (y / 64.0f) * scale;
                    vz = (z / 64.0f) * scale;
                } else if (cmd == 0x25) { // VTX_XY
                    vx = ((s16)(params[0] & 0xFFFF) / 4096.0f) * scale;
                    vy = ((s16)((params[0] >> 16) & 0xFFFF) / 4096.0f) * scale;
                } else if (cmd == 0x26) { // VTX_XZ
                    vx = ((s16)(params[0] & 0xFFFF) / 4096.0f) * scale;
                    vz = ((s16)((params[0] >> 16) & 0xFFFF) / 4096.0f) * scale;
                } else if (cmd == 0x27) { // VTX_YZ
                    vy = ((s16)(params[0] & 0xFFFF) / 4096.0f) * scale;
                    vz = ((s16)((params[0] >> 16) & 0xFFFF) / 4096.0f) * scale;
                } else if (cmd == 0x28) { // VTX_DIFF
                    s32 dx = ((s32)(params[0] << 22)) >> 22;
                    s32 dy = ((s32)(params[0] << 12)) >> 22;
                    s32 dz = ((s32)(params[0] << 2)) >> 22;
                    vx += (dx / 4096.0f) * scale;
                    vy += (dy / 4096.0f) * scale;
                    vz += (dz / 4096.0f) * scale;
                }

                Vtx3D v = { vx, vy, vz, cr, cg, cb };
                if (primType == 0) { // TRIANGLES
                    vbuf[vcount++] = v;
                    if (vcount == 3) {
                        add_tri(vbuf[0], vbuf[1], vbuf[2]);
                        vcount = 0;
                    }
                } else if (primType == 1) { // QUADS
                    vbuf[vcount++] = v;
                    if (vcount == 4) {
                        add_tri(vbuf[0], vbuf[1], vbuf[2]);
                        add_tri(vbuf[0], vbuf[2], vbuf[3]);
                        vcount = 0;
                    }
                } else if (primType == 2) { // TRIANGLE_STRIP
                    if (vcount < 3) {
                        vbuf[vcount++] = v;
                        if (vcount == 3) add_tri(vbuf[0], vbuf[1], vbuf[2]);
                    } else {
                        if (vcount & 1) add_tri(vbuf[1], vbuf[0], v);
                        else add_tri(vbuf[0], vbuf[1], v);
                        vbuf[0] = vbuf[1];
                        vbuf[1] = v;
                        vcount++;
                    }
                } else if (primType == 3) { // QUAD_STRIP
                    if (vcount < 4) {
                        vbuf[vcount++] = v;
                        if (vcount == 4) {
                            add_tri(vbuf[0], vbuf[1], vbuf[3]);
                            add_tri(vbuf[0], vbuf[3], vbuf[2]);
                        }
                    } else {
                        vbuf[0] = vbuf[2];
                        vbuf[1] = vbuf[3];
                        vbuf[2] = v;
                        vcount = 3;
                    }
                }
            }
        }
    }
}

extern "C" int PS2_BMD_Load(const char* nds_path) {
    FILE* f = PS2_FS_OpenByPath(nds_path);
    if (!f) return 0;

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsize < 0x40) { fclose(f); return 0; }

    u8* data = (u8*)malloc(fsize);
    if (!data) { fclose(f); return 0; }
    fread(data, 1, fsize, f);
    fclose(f);

    u32 scaleShift = *(u32*)(data + 0x00);
    float scale = (scaleShift < 16) ? (float)(1 << scaleShift) : 1.0f;

    u32 numDLs = *(u32*)(data + 0x0C);
    u32 offDLs = *(u32*)(data + 0x10);

    if (offDLs + numDLs * 0x10 <= (u32)fsize) {
        for (u32 i = 0; i < numDLs; i++) {
            const u8* entry = data + offDLs + i * 0x10;
            u32 dlSize = *(u32*)(entry + 0x08);
            u32 dlOff  = *(u32*)(entry + 0x0C);
            if (dlOff + dlSize <= (u32)fsize && dlSize > 0) {
                parse_gx_dl(data + dlOff, dlSize, scale);
            }
        }
    }

    free(data);
    return meshTriCount;
}

extern "C" void PS2_BMD_Render(float angleY, float camY, float camZ) {
    float c = cosf(angleY);
    float s = sinf(angleY);

    for (int i = 0; i < meshTriCount; i++) {
        float x[3], y[3], z[3];
        for (int k = 0; k < 3; k++) {
            float rx = meshTris[i].v[k].x * c - meshTris[i].v[k].z * s;
            float rz = meshTris[i].v[k].x * s + meshTris[i].v[k].z * c;
            x[k] = rx;
            y[k] = meshTris[i].v[k].y - camY;
            z[k] = rz + camZ;
        }
        // Sombreado direccional simple para distinguir volumen 3D
        u8 shade = (u8)(180 + (i % 75));
        u8 r = (u8)((meshTris[i].v[0].r * shade) / 255);
        u8 g = (u8)((meshTris[i].v[0].g * shade) / 255);
        u8 b = (u8)((meshTris[i].v[0].b * shade) / 255);
        PS2_GFX_DrawTri3D(x[0], y[0], z[0], x[1], y[1], z[1], x[2], y[2], z[2], r, g, b);
    }
}
