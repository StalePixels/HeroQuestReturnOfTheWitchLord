/* Plays the original's sound code and ours side by side, and compares the AY registers in each frame.
 * usage: sound FILES tune|effect NUMBER FRAMES */
#define NO_MAIN
#include "../rules/original.c"
uint8_t snd_memory[65536];
volatile uint8_t effect_asked = 0xFF, tune_asked = 0xFE;
static uint8_t chips[2][16];
void ay_out(uint8_t chip, uint8_t reg, uint8_t v) { chips[chip == 0xFE][reg] = v; }
#include "../../src/snd/snd.h"
static void call(int a, int d, int e)
{
    int guard = 0;
    Z.r[7] = a; Z.r[2] = d; Z.r[3] = e; Z.sp = 0x7000; push(0x0001); Z.pc = 0xD388;
    while (Z.pc != 1 && ++guard < 2000000) step();
    if (guard >= 2000000) { printf("the original does not return\n"); exit(2); }
}
int main(int argc, char **argv)
{
    int n = atoi(argv[3]), frames = atoi(argv[4]), f, i, bad = 0, fx = *argv[2] == 'e', changes = 0;
    static uint8_t last[16];
    boot(argv[1]);
    memcpy(M + 0xC000, bank[4], 16384); memcpy(snd_memory + 0xC000, bank[4], 16384); top = 4;
    snd_setup();
    call(5, 0, 0);
    if (fx) { M[0xD506] = 0; call(4, 0, n); effect_asked = n; }
    else { call(2, n, 0); tune_asked = n; }
    for (f = 0; f < frames; ++f) {
        const uint8_t *c = chips[fx];
        call(0, 0, 0); call(1, 0, 0);
        snd_frame();
        if (memcmp(last, ay, 16)) ++changes, memcpy(last, ay, 16);
        for (i = fx ? 4 : 0; i < 11; ++i) {
            int a = ay[i], b = c[i];
            if (fx && (i == 8 || i == 9)) continue;
            if (i == 6 && (ay[7] & 0x38) == 0x38) continue;                   /* nothing uses the noise */
            if (fx && i == 10 && (ay[7] & 0x24) == 0x24 && !(b & 15)) continue;     /* silent by the mixer, or by the volume */
            if (a != b && bad++ < 6) printf("frame %d register %d: original %02X, ours %02X\n", f, i, a, b);
        }
        if (getenv("SHOW") && f < 12) printf("%2d orig %04X %04X %04X v %X %X %X m %02X    ours %04X %04X %04X v %X %X %X m %02X\n", f, ay[0]|ay[1]<<8, ay[2]|ay[3]<<8, ay[4]|ay[5]<<8, ay[8], ay[9], ay[10], ay[7], c[0]|c[1]<<8, c[2]|c[3]<<8, c[4]|c[5]<<8, c[8], c[9], c[10], c[7]);
        if (bad && !getenv("SHOW")) break;
    }
    printf("%s %d: %d frames, %d changes, %s\n", argv[2], n, f, changes, bad ? "DIFFERENT" : "equal");
    return bad != 0;
}
