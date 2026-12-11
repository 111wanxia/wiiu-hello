#include <gfd.h>
#include <gx2/draw.h>
#include <gx2/shaders.h>
#include <gx2/mem.h>
#include <gx2/registers.h>
#include <gx2r/draw.h>
#include <gx2r/buffer.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <whb/proc.h>
#include <whb/gfx.h>
#include <whb/log.h>
#include <whb/log_udp.h>

#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <coreinit/debug.h>
#include <vpad/input.h>

#define TILE_COUNT 6
#define VERTS_PER_TILE 6

typedef struct {
    float r, g, b;
    const char *name;
} TileInfo;

static const TileInfo tiles[TILE_COUNT] = {
    { 0.15f, 0.45f, 0.90f, "Fast Racing Neo"  },
    { 0.90f, 0.35f, 0.20f, "Shovel Knight"    },
    { 0.20f, 0.70f, 0.40f, "Pushmo World"     },
    { 0.65f, 0.35f, 0.80f, "Steamworld Dig"   },
    { 0.90f, 0.75f, 0.15f, "Nano Assault Neo" },
    { 0.20f, 0.65f, 0.75f, "Wii Sports Club"  },
};

static float sPositions[TILE_COUNT * VERTS_PER_TILE * 4];
static float sColours[TILE_COUNT * VERTS_PER_TILE * 4];

static WHBGfxShaderGroup group;
static GX2RBuffer positionBuffer = { 0 };
static GX2RBuffer colourBuffer   = { 0 };

static int sel = 0;

static void setQuad(int idx, float x0, float y0, float x1, float y1,
                    float r, float g, float b)
{
    int base = idx * VERTS_PER_TILE;
    float px[VERTS_PER_TILE] = { x0, x1, x0, x0, x1, x1 };
    float py[VERTS_PER_TILE] = { y0, y0, y1, y1, y0, y1 };
    int i;

    for (i = 0; i < VERTS_PER_TILE; i++) {
        int v = (base + i) * 4;
        sPositions[v + 0] = px[i];
        sPositions[v + 1] = py[i];
        sPositions[v + 2] = 0.0f;
        sPositions[v + 3] = 1.0f;

        sColours[v + 0] = r;
        sColours[v + 1] = g;
        sColours[v + 2] = b;
        sColours[v + 3] = 1.0f;
    }
}

static void buildGeometry(void)
{
    int i;
    for (i = 0; i < TILE_COUNT; i++) {
        int col = i % 3;
        int row = i / 3;

        float x0 = -0.95f + col * 0.65f;
        float x1 = x0 + 0.55f;
        float y1 = 0.90f - row * 0.75f;
        float y0 = y1 - 0.55f;

        float r = tiles[i].r;
        float g = tiles[i].g;
        float b = tiles[i].b;

        if (i == sel) {
            r = r * 0.4f + 0.6f;
            g = g * 0.4f + 0.6f;
            b = b * 0.4f + 0.6f;
        } else {
            r *= 0.55f;
            g *= 0.55f;
            b *= 0.55f;
        }

        setQuad(i, x0, y0, x1, y1, r, g, b);
    }
}

static void uploadGeometry(void)
{
    void *p;
    void *c;

    p = GX2RLockBufferEx(&positionBuffer, 0);
    memcpy(p, sPositions, sizeof(sPositions));
    GX2RUnlockBufferEx(&positionBuffer, 0);

    c = GX2RLockBufferEx(&colourBuffer, 0);
    memcpy(c, sColours, sizeof(sColours));
    GX2RUnlockBufferEx(&colourBuffer, 0);
}

static void drawScene(void)
{
    GX2SetFetchShader(&group.fetchShader);
    GX2SetVertexShader(group.vertexShader);
    GX2SetPixelShader(group.pixelShader);
    GX2RSetAttributeBuffer(&positionBuffer, 0, positionBuffer.elemSize, 0);
    GX2RSetAttributeBuffer(&colourBuffer, 1, colourBuffer.elemSize, 0);
    GX2DrawEx(GX2_PRIMITIVE_MODE_TRIANGLES, TILE_COUNT * VERTS_PER_TILE, 0, 1);
}

int main(int argc, char **argv)
{
    FILE *gshFile;
    uint32_t gshSize;
    void *gshData;
    VPADStatus status;
    VPADReadError err;
    uint32_t held = 0;
    uint32_t prev = 0;
    uint32_t pressed = 0;
    int dirty = 1;

    WHBLogUdpInit();
    WHBProcInit();
    WHBGfxInit();
    VPADInit();

    gshFile = fopen("/vol/content/pos_col_shader.gsh", "r");
    if (!gshFile) {
        OSFatal("Failed to open shader");
    }

    fseek(gshFile, 0, SEEK_END);
    gshSize = ftell(gshFile);
    rewind(gshFile);

    gshData = malloc(gshSize);
    if (fread(gshData, 1, gshSize, gshFile) != gshSize) {
        OSFatal("Failed to read shader");
    }
    fclose(gshFile);

    memset(&group, 0, sizeof(group));
    if (!WHBGfxLoadGFDShaderGroup(&group, 0, gshData)) {
        OSFatal("Failed to load shader group");
    }

    WHBGfxInitShaderAttribute(&group, "aPosition", 0, 0, GX2_ATTRIB_FORMAT_FLOAT_32_32_32_32);
    WHBGfxInitShaderAttribute(&group, "aColour",   1, 0, GX2_ATTRIB_FORMAT_FLOAT_32_32_32_32);
    WHBGfxInitFetchShader(&group);

    free(gshData);

    positionBuffer.flags = GX2R_RESOURCE_BIND_VERTEX_BUFFER |
                           GX2R_RESOURCE_USAGE_CPU_WRITE |
                           GX2R_RESOURCE_USAGE_GPU_READ;
    positionBuffer.elemSize  = 4 * 4;
    positionBuffer.elemCount = TILE_COUNT * VERTS_PER_TILE;
    GX2RCreateBuffer(&positionBuffer);

    colourBuffer.flags = GX2R_RESOURCE_BIND_VERTEX_BUFFER |
                         GX2R_RESOURCE_USAGE_CPU_WRITE |
                         GX2R_RESOURCE_USAGE_GPU_READ;
    colourBuffer.elemSize  = 4 * 4;
    colourBuffer.elemCount = TILE_COUNT * VERTS_PER_TILE;
    GX2RCreateBuffer(&colourBuffer);

    while (WHBProcIsRunning()) {
        memset(&status, 0, sizeof(status));
        VPADRead(VPAD_CHAN_0, &status, 1, &err);

        prev = held;
        held = status.hold;
        pressed = held & ~prev;

        if (err == VPAD_READ_SUCCESS) {
            if (pressed & VPAD_BUTTON_PLUS) {
                break;
            }
            if (pressed & VPAD_BUTTON_RIGHT) {
                if ((sel % 3) < 2) { sel++; dirty = 1; }
            }
            if (pressed & VPAD_BUTTON_LEFT) {
                if ((sel % 3) > 0) { sel--; dirty = 1; }
            }
            if (pressed & VPAD_BUTTON_DOWN) {
                if (sel < 3) { sel += 3; dirty = 1; }
            }
            if (pressed & VPAD_BUTTON_UP) {
                if (sel >= 3) { sel -= 3; dirty = 1; }
            }
        }

        if (dirty) {
            buildGeometry();
            uploadGeometry();
            dirty = 0;
        }

        WHBGfxBeginRender();

        WHBGfxBeginRenderTV();
        WHBGfxClearColor(0.06f, 0.08f, 0.12f, 1.0f);
        drawScene();
        WHBGfxFinishRenderTV();

        WHBGfxBeginRenderDRC();
        WHBGfxClearColor(0.06f, 0.08f, 0.12f, 1.0f);
        drawScene();
        WHBGfxFinishRenderDRC();

        WHBGfxFinishRender();

        OSSleepTicks(OSMillisecondsToTicks(16));
    }

    GX2RDestroyBufferEx(&positionBuffer, 0);
    GX2RDestroyBufferEx(&colourBuffer, 0);

    VPADShutdown();
    WHBGfxShutdown();
    WHBProcShutdown();
    WHBLogUdpDeinit();
    return 0;
}
