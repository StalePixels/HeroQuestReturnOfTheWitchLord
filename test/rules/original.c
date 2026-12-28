/* The original's own program on a small 128K Spectrum, driven by a script on stdin.
 *
 * usage: original DIRECTORY < SCRIPT
 * DIRECTORY has the files of the disk (tools/map/extract.py writes them).
 *
 * A script has one command in each line:
 *   run FRAMES [KEYS]          run, with these keys down: the keys z x o k and s for SPACE
 *   until ADDRESS FRAMES       run until the program is at this address
 *   shot NAME                  write the screen, 6912 bytes
 *   dump NAME ADDRESS LENGTH   write memory
 *   poke ADDRESS BYTE...       change memory
 *   random BYTE...             the values that LD A,R gives, over and over
 *   seed N                     or from a generator
 *   log ADDRESS NAME           from now on, print a line each time the program is there
 *   ay NAME                    write the AY registers after each frame to a file
 * Numbers are hexadecimal, except FRAMES and N.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void port_out_(unsigned p, unsigned v);
#define PORT_OUT(p, v) port_out_(p, v)
#include "z80.h"

#define FRAME 70908
static u8 bank[8][16384], ay[16], rnd[4096];
static int top, ay_n, rnd_n, rnd_at;
static unsigned rnd_seed = 1;
static u8 keys[8];
static unsigned long long next_int = FRAME, draws;
static u8 watch[65536];
static FILE *ay_file;

static u8 port_in(u16 p)
{
    u8 v = 0x1F; int i;
    if (p & 1)
        return (p & 0xFF) == 0x1F ? 0 : 0xFF;
    for (i = 0; i < 8; ++i)
        if (!(p >> 8 & 1 << i))
            v &= ~keys[i];
    return v | 0xA0 | 0x40;
}
static void port_out_(unsigned p, unsigned v)
{
    if ((p & 0xC002) == 0xC000) ay_n = v & 15;
    else if ((p & 0xC002) == 0x8000) ay[ay_n] = v;
    else if (!(p & 0x8002)) {
        memcpy(bank[top], M + 0xC000, 16384);
        top = v & 7;
        memcpy(M + 0xC000, bank[top], 16384);
    }
}
static u8 read_r(void)
{
    ++draws;
    if (rnd_n) { u8 v = rnd[rnd_at]; rnd_at = (rnd_at + 1) % rnd_n; return v; }
    rnd_seed = rnd_seed * 1103515245u + 12345u;
    return rnd_seed >> 16 & 127;
}
static int iff = 1;
static int frame(int stop)      /* one frame, or less when the program comes to `stop` */
{
    while (ticks < next_int) {
        u8 op = M[Z.pc];
        if (Z.halted) { ticks = next_int; break; }
        if (Z.pc == stop) return 1;
        if (watch[Z.pc]) printf("at %04X draws %llu T %llu A %02X BC %04X DE %04X HL %04X IX %04X IY %04X\n", Z.pc, draws, ticks, Z.r[A], pair(0), pair(1), pair(2), Z.ix, Z.iy);
        if (op == 0xF3) iff = 0;
        if (op == 0xFB) iff = 1;
        step();
    }
    if (iff) {
        Z.halted = 0; iff = 0;
        push(Z.pc);
        Z.pc = rd16(0xFEFF);
        ticks += 19;
    }
    next_int += FRAME;
    if (ay_file) fwrite(ay, 1, 16, ay_file);
    return 0;
}
static void boot(const char *dir);
static void load(const char *dir, const char *name, u8 *to)
{
    char path[1024]; FILE *f;
    snprintf(path, sizeof path, "%s/%s.bin", dir, name);
    if (!(f = fopen(path, "rb"))) { perror(path); exit(2); }
    if (!fread(to, 1, 65536, f)) exit(2);
    fclose(f);
}
static void save(const char *name, const u8 *p, int n)
{
    FILE *f = fopen(name, "wb");
    if (!f) { perror(name); exit(2); }
    fwrite(p, 1, n, f);
    fclose(f);
}
static void boot(const char *dir)
{
    static u8 b[65536 * 2];

    load(dir, "game", b); memcpy(M + 0x6400, b, 0x9C00);
    load(dir, "lev1", bank[1] + 0x1000);
    load(dir, "lev8", bank[3]); load(dir, "music", bank[4]);
    load(dir, "shop", bank[6]); load(dir, "pics", bank[7]);
    Z.pc = 0x6400;
}
#ifndef NO_MAIN
int main(int argc, char **argv)
{
    static char line[65536];
    if (argc < 2) return 2;
    boot(argv[1]);
    while (fgets(line, sizeof line, stdin)) {
        char cmd[32], name[512]; int n = 0, x = 0, i, a; unsigned q, len;
        char *p = line;
        if (sscanf(line, "%31s%n", cmd, &n) != 1 || *cmd == '#') continue;
        p += n;
        if (!strcmp(cmd, "run") || !strcmp(cmd, "until")) {
            int stop = -1;
            memset(keys, 0, 8);
            if (*cmd == 'u') { sscanf(p, "%x%n", &q, &n); p += n; stop = q; }
            sscanf(p, "%d%n", &x, &n); p += n;
            for (; *p; ++p) switch (*p) {
                case 'z': keys[0] |= 2; break;
                case 'x': keys[0] |= 4; break;
                case 's': keys[7] |= 1; break;
                case 'o': keys[5] |= 2; break;
                case 'k': keys[6] |= 4; break;
            }
            for (i = 0; i < x; ++i) if (frame(stop)) break;
            if (stop >= 0 && i == x) printf("NOT THERE %04X\n", stop);
        } else if (!strcmp(cmd, "shot")) { sscanf(p, "%s", name); save(name, M + 0x4000, 6912); }
        else if (!strcmp(cmd, "dump")) { sscanf(p, "%s %x %x", name, &q, &len); save(name, M + q, len); }
        else if (!strcmp(cmd, "poke")) { sscanf(p, "%x%n", &q, &n); p += n; for (a = q; sscanf(p, "%x%n", &q, &n) == 1; p += n) M[a++] = q; }
        else if (!strcmp(cmd, "random")) { rnd_n = rnd_at = 0; for (; sscanf(p, "%x%n", &q, &n) == 1; p += n) rnd[rnd_n++] = q; }
        else if (!strcmp(cmd, "seed")) { rnd_n = 0; sscanf(p, "%u", &rnd_seed); }
        else if (!strcmp(cmd, "log")) { sscanf(p, "%x", &q); watch[q] = 1; }
        else if (!strcmp(cmd, "ay")) { sscanf(p, "%s", name); ay_file = fopen(name, "wb"); }
        else { fprintf(stderr, "unknown: %s", line); return 2; }
    }
    if (ay_file) fclose(ay_file);
    printf("end pc %04X frames %llu draws %llu\n", Z.pc, ticks / FRAME, draws);
    return 0;
}
#endif
