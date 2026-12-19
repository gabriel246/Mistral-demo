#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <mgba/core/core.h>
#include <mgba/core/interface.h>
#include <mgba-util/vfs.h>

#define MAXEV 4096
struct Ev { int frame; unsigned keys; char cmd[16]; char arg[256]; int n; };
static struct Ev evs[MAXEV]; static int nevs = 0;

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s rom.gba script.txt\n", argv[0]); return 1; }
    FILE* f = fopen(argv[2], "r");
    if (!f) { perror("script"); return 1; }
    char line[512]; int maxframe = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        struct Ev* e = &evs[nevs];
        e->keys = 0; e->n = 0; e->arg[0] = 0; e->cmd[0] = 0;
        int got = sscanf(line, "%d %x %15s %255s %d", &e->frame, &e->keys, e->cmd, e->arg, &e->n);
        if (got < 3) continue;
        if (e->frame > maxframe) maxframe = e->frame;
        nevs++;
    }
    fclose(f);
    for (int i = 1; i < nevs; i++) {
        struct Ev tmp = evs[i];
        int j = i - 1;
        while (j >= 0 && evs[j].frame > tmp.frame) {
            evs[j + 1] = evs[j];
            j--;
        }
        evs[j + 1] = tmp;
    }

    struct mCore* core = mCoreFind(argv[1]);
    if (!core) { fprintf(stderr, "no core found\n"); return 1; }
    mCoreInitConfig(core, "harness");
    if (!core->init(core)) { fprintf(stderr, "core init failed\n"); return 1; }
    core->opts.skipBios = getenv("GBA_SKIP_BIOS") ? atoi(getenv("GBA_SKIP_BIOS")) : 1;
    core->opts.useBios = false;
    core->opts.rewindEnable = false;
    if (!mCoreLoadFile(core, argv[1])) { fprintf(stderr, "ROM load failed\n"); return 1; }
    static color_t buf[240 * 160];
    core->setVideoBuffer(core, buf, 240);
    core->reset(core);

    int ei = 0;
    for (int frame = 0; frame <= maxframe; frame++) {
        while (ei < nevs && evs[ei].frame == frame) {
            struct Ev* e = &evs[ei++];
            core->setKeys(core, e->keys);
            if (!strcmp(e->cmd, "shot")) {
                char path[300]; snprintf(path, sizeof path, "%s.png", e->arg);
                struct VFile* vf = VFileOpen(path, O_WRONLY | O_CREAT | O_TRUNC);
                if (vf) { mCoreTakeScreenshotVF(core, vf); vf->close(vf); printf("shot %d %s\n", frame, path); }
                else printf("shotfail %s\n", path);
            } else if (!strcmp(e->cmd, "poke")) {
                core->busWrite32(core, strtoul(e->arg, 0, 0), (uint32_t)e->n);
            } else if (!strcmp(e->cmd, "poke16")) {
                core->busWrite16(core, strtoul(e->arg, 0, 0), (uint16_t)e->n);
            } else if (!strcmp(e->cmd, "dump")) {
                unsigned addr = strtoul(e->arg, 0, 0);
                printf("dump %d", frame);
                for (int i = 0; i < e->n; i++) printf(" %08x", core->busRead32(core, addr + 4 * i));
                printf("\n");
            }
        }
        core->runFrame(core);
    }
    core->deinit(core);
    return 0;
}
