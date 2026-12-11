#include <whb/proc.h>
#include <whb/gfx.h>
#include <whb/log.h>
#include <whb/log_udp.h>
#include <coreinit/time.h>
#include <coreinit/thread.h>
#include <math.h>

int main(int argc, char **argv)
{
    WHBProcInit();
    WHBLogUdpInit();
    WHBGfxInit();

    WHBLogPrint("Hello Wii U! This is my own homebrew app.");
    WHBLogPrint("Built with devkitPPC + wut on GitHub Actions.");

    float t = 0.0f;

    while (WHBProcIsRunning()) {
        t += 0.02f;

        float pulse = (sinf(t) + 1.0f) * 0.5f;

        WHBGfxBeginRender();
        WHBGfxClearColor(0.10f + 0.35f * pulse, 0.20f, 0.55f, 1.0f);
        WHBGfxFinishRender();

        OSSleepTicks(OSMillisecondsToTicks(16));
    }

    WHBGfxShutdown();
    WHBLogUdpDeinit();
    WHBProcShutdown();

    return 0;
}
