#include <whb/proc.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <coreinit/screen.h>
#include <vpad/input.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    const char *id;
    const char *size;
    const char *desc;
} Game;

static const Game games[] = {
    { "Fast Racing Neo",   "000500001012F000", "1 GB",   "未来竞速，速度感极强" },
    { "Shovel Knight",     "000500001016E100", "0.5 GB", "复古像素横版动作" },
    { "Pushmo World",      "0005000010171F00", "0.5 GB", "推方块解谜，250 关" },
    { "Steamworld Dig",    "000500001018F100", "0.4 GB", "挖矿探索小品" },
    { "Nano Assault Neo",  "0005000010110100", "0.3 GB", "双摇杆射击" },
    { "Wii Sports Club",   "0005000010144D00", "1.5 GB", "体感网球保龄球" },
};
static int gameCount = sizeof(games) / sizeof(games[0]);

static void *tvBuf;
static void *drcBuf;
static int  sel = 0;
static int  inDetail = 0;

static void put(int screen, int row, const char *text)
{
    OSScreenPutFontEx(screen, 0, row, text);
}

static void drawScreen(int screen, const char *title)
{
    char line[128];
    int i;

    OSScreenClearBufferEx(screen, 0);

    put(screen, 0, title);
    put(screen, 1, "----------------------------------------");

    if (!inDetail) {
        for (i = 0; i < gameCount; i++) {
            sprintf(line, "%s %-20s %8s", (i == sel) ? ">" : " ", games[i].name, games[i].size);
            put(screen, 3 + i, line);
        }
        put(screen, 3 + gameCount + 1, "[Up/Down] Select   [A] Detail   [HOME] Exit");
    } else {
        put(screen, 3, games[sel].name);
        put(screen, 4, games[sel].desc);
        put(screen, 6, "Title ID:");
        put(screen, 7, games[sel].id);
        sprintf(line, "Size: %s", games[sel].size);
        put(screen, 9, line);
        put(screen, 12, "[B] Back   [HOME] Exit");
    }

    OSScreenFlipBuffersEx(screen);
}

int main(int argc, char **argv)
{
    VPADStatus status;
    VPADReadError err;
    uint32_t held = 0;
    uint32_t pressed = 0;

    WHBProcInit();

    VPADInit();
    OSScreenInit();

    tvBuf  = memalign(0x100, OSScreenGetBufferSizeEx(SCREEN_TV));
    drcBuf = memalign(0x100, OSScreenGetBufferSizeEx(SCREEN_DRC));

    OSScreenSetBufferEx(SCREEN_TV, tvBuf);
    OSScreenSetBufferEx(SCREEN_DRC, drcBuf);

    OSScreenEnableEx(SCREEN_TV, 1);
    OSScreenEnableEx(SCREEN_DRC, 1);

    OSScreenClearBufferEx(SCREEN_TV, 0);
    OSScreenClearBufferEx(SCREEN_DRC, 0);
    OSScreenFlipBuffersEx(SCREEN_TV);
    OSScreenFlipBuffersEx(SCREEN_DRC);

    while (WHBProcIsRunning()) {
        memset(&status, 0, sizeof(status));
        VPADRead(VPAD_CHAN_0, &status, 1, &err);

        uint32_t prev = held;
        held = status.hold;

        if (err == VPAD_READ_SUCCESS) {
            pressed = held & ~prev;

            if (inDetail) {
                if (pressed & VPAD_BUTTON_B) {
                    inDetail = 0;
                }
            } else {
                if (pressed & VPAD_BUTTON_DOWN) {
                    sel = (sel + 1) % gameCount;
                }
                if (pressed & VPAD_BUTTON_UP) {
                    sel = (sel + gameCount - 1) % gameCount;
                }
                if (pressed & VPAD_BUTTON_A) {
                    inDetail = 1;
                }
            }
        }

        drawScreen(SCREEN_TV,  "  WII U SHOP  ");
        drawScreen(SCREEN_DRC, "  WII U SHOP  ");

        OSSleepTicks(OSMillisecondsToTicks(33));
    }

    OSScreenShutdown();
    VPADShutdown();
    WHBProcShutdown();

    return 0;
}
