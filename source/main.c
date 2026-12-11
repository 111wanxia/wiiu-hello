#include <whb/proc.h>
#include <whb/gfx.h>
#include <whb/log.h>
#include <whb/log_udp.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>

int main(int argc, char **argv)
{
    WHBProcInit();
    WHBLogUdpInit();
    WHBGfxInit();

    WHBLogPrint("Hello Wii U! Built on GitHub Actions.");

    float t = 0.0f;

    while (WHBProcIsRunning()) {
        t += 0.01f;
        if (t > 1.0f) t = 0.0f;

        float pulse;
        if (t < 0.5f) {
            pulse = t * 2.0f;
        } else {
            pulse = (1.0f - t) * 2.0f;
        }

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
