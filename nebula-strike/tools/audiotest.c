#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <mgba/core/core.h>
#include <mgba/core/interface.h>
#include <mgba/core/blip_buf.h>

static struct blip_t* ch[2];
static double sumsq[2];
static int peak[2];
static int nsamples[2];

static void drain(int c)
{
    short buf[4096];
    int avail = blip_samples_avail(ch[c]);
    while (avail > 0) {
        int n = blip_read_samples(ch[c], buf, avail > 4096 ? 4096 : avail, 0);
        for (int i = 0; i < n; i++) {
            sumsq[c] += (double)buf[i] * buf[i];
            if (abs(buf[i]) > peak[c])
                peak[c] = abs(buf[i]);
        }
        nsamples[c] += n;
        avail = blip_samples_avail(ch[c]);
    }
}

static void report(const char* tag)
{
    for (int c = 0; c < 2; c++) {
        double rms = nsamples[c] ? sqrt(sumsq[c] / nsamples[c]) : 0.0;
        printf("%s ch%d rms=%.1f peak=%d n=%d\n", tag, c, rms, peak[c], nsamples[c]);
        sumsq[c] = 0;
        peak[c] = 0;
        nsamples[c] = 0;
    }
}

int main(int argc, char** argv)
{
    struct mCore* core = mCoreFind(argv[1]);
    mCoreInitConfig(core, "audiotest");
    if (!core->init(core)) return 1;
    core->opts.skipBios = true;
    core->opts.useBios = false;
    if (!mCoreLoadFile(core, argv[1])) return 1;
    static color_t buf[240 * 160];
    core->setVideoBuffer(core, buf, 240);
    core->reset(core);
    for (int c = 0; c < 2; c++) {
        ch[c] = core->getAudioChannel(core, c);
        if (ch[c])
            blip_set_rates(ch[c], 16777216.0, 44100.0);
        printf("ch%d blip %p\n", c, (void*)ch[c]);
    }

    for (int frame = 0; frame < 200; frame++) {
        uint32_t keys = 0;
        if (frame == 90)
            keys = 8;
        if (frame >= 100)
            keys = 1;
        core->setKeys(core, keys);
        if (frame == 60)
            core->busWrite16(core, 0x04000082, 0x0002);
        if (frame == 30) {
            printf("SOUNDCNT_L/H %08x X/BIAS %08x\n",
                core->busRead32(core, 0x04000080), core->busRead32(core, 0x04000084));
            printf("DMA1 %08x %08x %08x %08x\n",
                core->busRead32(core, 0x040000BC), core->busRead32(core, 0x040000C0),
                core->busRead32(core, 0x040000C4), core->busRead32(core, 0x040000C8));
            printf("TM0 %08x\n", core->busRead32(core, 0x04000100));
        }
        core->runFrame(core);
        for (int c = 0; c < 2; c++) {
            if (ch[c]) {
                blip_end_frame(ch[c], 280896);
                drain(c);
            }
        }
        if (frame == 59)
            report("music");
        if (frame == 89)
            report("silence");
        if (frame == 199)
            report("sfx");
    }
    return 0;
}
