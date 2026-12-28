/* Plays each sound of src/game/sound.c on this computer: host MUSIC. */
#include <stdio.h>
#include <string.h>
#include "game/state.h"
#include "game/machine.h"
#include "game/tunes.h"
#include "z80.h"

static int frame, reg;
void z80_outp(unsigned port, unsigned char v)
{
    if (port == 0xFFFD) reg = v;
    else printf("%d %d %d\n", frame, reg, v);
}

int main(int c, char **v)
{
    static uint8_t block[0x394];
    FILE *f = fopen(v[1], "rb");
    int fast, level, n;

    if (c != 2 || !f || fread(block, 1, sizeof block, f) != sizeof block) return 1;
    memcpy(tune_bytes, block, sizeof tune_bytes);
    memcpy(tune_tables, block + 0x1CA, sizeof tune_tables);
    sound_start();
    for (fast = 0; fast != 2; ++fast)
        for (level = 2; level; --level)
            for (n = 0; n != 15; ++n) {
                if (fast && n != 1) continue;
                tune(TUNE_OFF);
                frame = -1000;
                freopen("/dev/null", "w", stderr);
                printf("quiet\n");
                for (frame = -40; frame; ++frame) sound_step();
                printf("sound %d level %d fast %d\n", n, level, fast);
                sound_level = level;
                counts[COUNT_SPEED] = fast * 0x50;
                tune(n);
                for (frame = 0; frame != 420; ++frame) sound_step();
            }
    return 0;
}
