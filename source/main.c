#include <whb/proc.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>

int main(int argc, char **argv)
{
    WHBProcInit();

    while (WHBProcIsRunning()) {
        OSSleepTicks(OSSecondsToTicks(1));
    }

    WHBProcShutdown();
    return 0;
}
