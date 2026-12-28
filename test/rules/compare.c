/* Plays the original and the rules side by side: the same commands, the same dice.
 *
 * usage: compare FILES SEED QUEST COMMANDS [-v]
 * After each command the whole state must be equal. It prints the first difference.
 */
#define NO_MAIN
#include "original.c"
#undef A
#undef B
#undef C
#undef D
#undef E
#undef F
#undef H
#undef L
#include "../../src/rules/rules.h"

uint8_t turn_ready_test(void), dice_count_test(void); void stop_walk_test(void);
static u8 F_game[65536], F_shop[65536], F_lev[2][65536];
static int verbose, commands_done;
static unsigned rng = 1;
static unsigned roll(unsigned n) { rng = rng * 1103515245u + 12345u; return (rng >> 15 & 0xFFFF) % n; }

/* ---- the original's tables */
uint8_t orig_byte(uint16_t a) { return F_game[a]; }
uint16_t orig_word(uint16_t a) { return F_game[a] | F_game[a + 1] << 8; }
uint8_t orig_shop(uint16_t a) { return F_shop[a]; }
static u16 quest_at;
uint8_t orig_quest(uint16_t o) { return F_lev[quest > 4][(u16)(quest_at + o)]; }

/* ---- the dice of the original, in their order */
static struct { u8 raw, face; } tape[100000];
static int tape_n, tape_at, short_tape;
static int next_draw(void)
{
    if (tape_at == tape_n) { short_tape = 1; return -1; }
    return tape_at++;
}
uint8_t chance(void) { int i = next_draw(); return i < 0 ? 0 : tape[i].raw; }
uint8_t die(void) { int i = next_draw(); return i < 0 ? 0 : tape[i].face; }

/* ---- what the player of this test wants */
static struct { int cmd, square, what, monster, list, row, who, again, x, y; } plan;
static char story[4000];
#define TELL(...) (story_n += snprintf(story + story_n, story_n < 3000 ? 900 : 0, __VA_ARGS__))
static int story_n, asked_monster;
uint8_t ask_command(void) { return 0; }
void ask_view(void) {}
void ask_step(uint8_t d) {}
void ask_panel(void) {}
void ask_message(uint16_t a) { TELL(" msg%04X", a); }
void ask_find(uint8_t n) { TELL(" find%d", n); }
void ask_find_text(uint16_t a) { TELL(" find%04X", a); }
void ask_line(uint16_t a) { TELL(" line%04X", a); }
void ask_damage(uint8_t n) { TELL(" damage%d", n); }
void ask_undead(uint8_t n) { TELL(" undead%d", n); }
void ask_death(uint8_t h) { TELL(" death%d", h); }
void ask_sound(uint8_t n) {}
void ask_wait(uint8_t n) {}
void ask_dice(uint8_t n) { TELL(" dice%d", n); }
uint8_t ask_search(void) { return plan.what; }
uint8_t ask_monster(void) { u8 n = asked_monster ? 0 : plan.monster; asked_monster = 1; TELL(" monster%d", n); return n; }
uint8_t ask_target(uint8_t w) { target_monster = plan.monster; target_at = AT(plan.x, plan.y); return plan.who; }
uint8_t ask_again(void) { TELL(" again"); return 0; }
void ask_things(void) { if (plan.list >= 0) TELL(" use%d", thing_use(plan.list, plan.row)); }
void ask_map(void) {}
void ask_fight(uint8_t n, uint8_t m) { TELL(" fight%d:%d-%d", n, skulls, shields); }
void ask_morcar(uint8_t e) {}
void ask_monster_step(uint8_t n) {}

/* ---- the original's side */
static int fire;
static void run_frames(int n, int f)
{
    keys[7] = f ? 1 : 0;
    while (n--) {
        while (ticks < next_int) {
            u8 op;
            if (Z.halted) { ticks = next_int; break; }
            op = M[Z.pc];
            if (Z.pc == 0x98E4) { tape[tape_n].face = Z.r[1]; }     /* after dec c, before ret */
            if (op == 0xF3) iff = 0;
            if (op == 0xFB) iff = 1;
            if (Z.pc == 0x98D7) { step(); tape[tape_n].raw = Z.r[7]; continue; }
            if (Z.pc == 0x98E4) { step(); ++tape_n; continue; }
            step();
        }
        if (iff) { Z.halted = 0; iff = 0; push(Z.pc); Z.pc = rd16(0xFEFF); ticks += 19; }
        next_int += FRAME;
    }
}
/* Which loop of the original waits for the player: the return address of the call in it. */
static int where(void)
{
    static const u16 loops[] = { 0x6E65, 0x72AB, 0x765F, 0x77CA, 0x7628, 0x7813, 0x8C2E, 0x6F1D, 0x8C5F, 0 };
    int i;
    for (i = 0; loops[i]; ++i) if (Z.pc == loops[i]) return loops[i];
    return 0;
}
static int run_to_loop(int max)
{
    unsigned long long end = ticks + (unsigned long long)max * FRAME;
    int w;
    keys[7] = 0;
    while (ticks < end) {
        if (ticks >= next_int) {
            if (iff) { Z.halted = 0; iff = 0; push(Z.pc); Z.pc = rd16(0xFEFF); ticks += 19; }
            next_int += FRAME;
        }
        if (Z.halted) { ticks = next_int; continue; }
        if ((w = where())) return w;
        { u8 op = M[Z.pc];
          if (op == 0xF3) iff = 0;
          if (op == 0xFB) iff = 1;
          if (Z.pc == 0x98D7) { step(); tape[tape_n].raw = Z.r[7]; continue; }
          if (Z.pc == 0x98E4) tape[tape_n++].face = Z.r[1];
          step(); }
    }
    return 0;
}
/* The loop, when nothing moves any more. */
static int settle(void)
{
    int i, w = 0, calm = 0;
    for (i = 0; i < 900 && calm < 3; ++i) {
        w = run_to_loop(3000);
        if (!w) return 0;
        calm = w != 0x6E65 || (!M[0xA6D5] && M[rd16(0xA6FB)] != 2 && !M[0xA6CF]) ? calm + 1 : 0;
        { u8 op = M[Z.pc]; if (op == 0xFB) iff = 1; step(); }
    }
    return w;
}
static int click(int px, int py)
{
    M[0xA76B] = px; M[0xA76C] = py;
    settle();
    M[0xA76B] = px; M[0xA76C] = py;
    run_frames(9, 1);
    run_frames(1, 0);
    return settle();
}
static int click_cell(int x, int y) { return click(12 + 8 * x + 4, 2 + 8 * y + 2); }
static int click_map(int x, int y) { return click(0x24 + 8 * x + 4, 12 + 8 * y + 4); }

/* ---- the comparison */
static int bad;
static void same(const char *what, int i, int a, int b)
{
    if (a != b && bad++ < 12) printf("  %s %d: original %02X, rules %02X\n", what, i, a, b);
}
static void take_state(void)        /* the rules start from the original's state */
{
    int i, j; const u8 *p;
    for (i = 0; i < SQUARES; ++i) { rooms[i] = M[0x6200 + i]; edges[i] = M[0x6400 + i]; things[i] = M[0x6600 + i]; }
}
static void compare(void)
{
    int i; const u8 *p;
    for (i = 0; i < SQUARES; ++i) {
        if (M[0x6200 + i] != rooms[i] || M[0x6400 + i] != edges[i] || M[0x6600 + i] != things[i]) {
            char t[40]; sprintf(t, "square %d,%d room/edge/thing", i % 26, i / 26);
            same(t, 0, M[0x6200 + i], rooms[i]); same(t, 1, M[0x6400 + i], edges[i]); same(t, 2, M[0x6600 + i], things[i]);
        }
    }
    for (i = 0; i < 4; ++i) {
        hero_t *h = heroes + i;
        p = M + 0xA701 + 26 * i;
        same("hero here", i, !!p[0], !!h->here);
        same("hero body", i, p[6], h->body);
        if (p[0]) {
            same("hero x", i, p[1], h->x); same("hero y", i, p[2], h->y); same("hero room", i, p[3], h->room); same("hero sprite", i, p[8], h->sprite);
            same("hero gold", i, p[9] | p[10] << 8, h->gold); same("hero spells", i, p[11] | p[12] << 8, h->spells);
            same("hero artefacts", i, p[13], h->artefacts); same("hero weapons", i, p[14], h->weapons); same("hero armour", i, p[15], h->armour);
            same("hero potions", i, p[16], h->potions); same("hero weapon", i, p[17], h->weapon); same("hero artefact", i, p[18], h->artefact);
            same("hero worn", i, p[19], h->worn); same("hero drunk", i, p[23], h->drunk); same("hero under", i, p[24], h->under);
        }
    }
    for (i = 0; i < 32; ++i) {
        monster_t *m = monsters + i;
        p = M + 0x6BB6 + 10 * i;
        same("monster here", i, p[0], m->here);
        if (p[0]) { same("monster x", i, p[1], m->x); same("monster y", i, p[2], m->y); same("monster room", i, p[3], m->room);
            same("monster flags", i, p[6], m->flags); same("monster body", i, p[7], m->body); }
    }
    for (i = 0; i < 86; ++i) same("find", i, M[0x7AD0 + i], finds[i]);
    for (i = 0; i < 26 && M[0x928B + i] != 0xFF; ++i) same("deck", i, M[0x928B + i], deck[i]);
    same("gone", 0, M[0xA6D3], gone);
    same("won", 0, M[0x9866], won);
}
static void begin(void)
{
    int i; const u8 *p;
    for (i = 0; i < 4; ++i) {
        hero_t *h = heroes + i;
        p = F_game + 0xA701 + 26 * i;
        h->body = p[6]; h->mind = p[7]; h->spells = p[11] | p[12] << 8; h->artefacts = p[13]; h->weapons = p[14]; h->armour = p[15];
        h->attack = p[20]; h->defence = p[21];
        alive[i] = 0xFF;
    }
}
/* Things that a player collects in many quests, given to both. */
static void gift(void)
{
    int i;
    for (i = 0; i < 4; ++i) {
        u8 *p = M + 0xA701 + 26 * i; hero_t *h = heroes + i;
        p[13] = h->artefacts = roll(32); p[14] = h->weapons = roll(128); p[15] = h->armour = (h->armour & 0x80) | roll(16) | (roll(4) ? 0 : 0x80);
        p[16] = h->potions = roll(128);
        h->spells = i > 1 ? roll(65536) & 0x3F3F : 0; p[11] = h->spells; p[12] = h->spells >> 8;
        p[6] = h->body = orig_byte(0x7DE4 + i) - roll(3);
    }
}
static int visible(int i) { return M[0x6200 + i] & 0x40; }

static const int pages_x[] = { 3, 3, 3, 16, 17 };

int main(int argc, char **argv)
{
    int seed = atoi(argv[2]), q = atoi(argv[3]), n = atoi(argv[4]), i, w, k, turn = 0, ours, cmd, t;
    static const char *names[] = { "nothing", "left", "right", "up", "down", "walk", "doors", "search", "fight", "things", "map", "end" };

    verbose = argc > 5;
    rng = seed * 7919 + q; rnd_seed = seed * 31 + 5;
    boot(argv[1]);
    memcpy(F_game, M, 65536); memcpy(F_shop + 0xC000, bank[6], 16384); memcpy(F_lev[0] + 0xC000, bank[1], 16384); memcpy(F_lev[1] + 0xC000, bank[3], 16384);
    quest = q;
    quest_at = F_shop[0x663C - 0x5B00 + 0xDB58 + 2 * q] | F_shop[0x663C - 0x5B00 + 0xDB58 + 2 * q + 1] << 8;
    /* through the menus: spells for the elf and the wizard, then the quest */
    run_frames(60, 0); run_frames(5, 1); run_frames(60, 0); run_frames(5, 1); run_frames(60, 0);
    keys[0] = 4; run_frames(5, 0); keys[0] = 0; run_frames(40, 0); run_frames(5, 1); run_frames(60, 0);
    for (i = 0; i < q; ++i) { keys[6] = 4; run_frames(3, 0); keys[6] = 0; run_frames(12, 0); }
    run_frames(5, 1);
    w = run_to_loop(400);
    if (w != 0x8C5F || M[0xA69D] != q) { printf("no quest: at %04X, quest %d\n", w, M[0xA69D]); return 2; }
    begin();
    for (i = 2; i < 4; ++i) heroes[i].spells = M[0xA701 + 26 * i + 11] | M[0xA701 + 26 * i + 12] << 8;
    short_tape = tape_at = tape_n = 0;
    quest_start();
    short_tape = 0;
    memcpy(deck, M + 0x928B, 26);
    tape_n = tape_at = 0;
    run_frames(4, 1);
    keys[7] = 0;
    for (i = 0; Z.pc != 0x923A; ++i) { if (i > 20000000) { printf("stuck at %04X, halted %d, interrupts %d\n", Z.pc, Z.halted, iff); return 2; } if (ticks >= next_int) { run_frames(1, 0); continue; } if (Z.halted) { ticks = next_int; continue; } { u8 op = M[Z.pc]; if (op == 0xF3) iff = 0; if (op == 0xFB) iff = 1; step(); } }
    for (i = 0; i < 4; ++i) heroes[i].room = 0;
    compare();
    if (bad) { printf("the start of quest %d is different\n", q); return 1; }
    run_frames(3, 0);
    memcpy(deck, M + 0x928B, 26);
    if (seed & 1) gift();
    hero = 0;
    /* the round */
    for (;;) {
        for (hero = 0; hero < 4; ++hero) {
            int before, mi, hb;
            if (!heroes[hero].here) continue;
            /* the original goes to this hero: the dice, or the next hero when the turn is lost */
            story_n = 0; *story = 0;
            tape_at = 0;
            w = settle();
            if (w == 0x8C5F || !w) goto finish;
            turn_used = 0; ours = turn_ready_test();
            if (!ours) { if (tape_at) { memmove(tape, tape + tape_at, sizeof *tape * (tape_n - tape_at)); tape_n -= tape_at; } if (verbose) printf("hero %d loses the turn%s\n", hero, story); continue; }
            memmove(tape, tape + tape_at, sizeof *tape * (tape_n - tape_at)); tape_n -= tape_at;
            if (w != 0x6F1D) { printf("hero %d: the original is at %04X, not at the dice\n", hero, w); return 1; }
            if (M[0xA6B4] != hero) { printf("the original plays hero %d, the rules %d\n", M[0xA6B4], hero); return 1; }
            room_enter();
            k = dice_count_test();
            same("dice", 0, M[0xA6D1], k);
            run_frames(12, 1);
            w = settle();
            over = done = 0;
            moves = M[0xA6A8];
            if (moves < 9 && roll(2)) moves = M[0xA6A8] = 9;
            tape_n = 0;
            stop_walk_test();
            compare();
            if (bad) { printf("hero %d at the start of the turn (command %d)\n", hero, commands_done); return 1; }
            if (seed & 2) {         /* to a random square, in both */
                static const int near[] = { 0x38, 0x40, 0x41, 0x4B, 0x50, 0x54 };
                do i = roll(494); while (!(rooms[i] & 63) || (things[i] && things[i] < 0x32) || things[i] > 0x37);
                if (roll(2)) {      /* beside a thing that matters */
                    int c[600], cn = 0, j;
                    for (j = 27; j < 467; ++j) if ((things[j] >= 0x34 || (things[j] && things[j] <= 32 && (monsters[things[j] - 1].type > 9 || !(monsters[things[j] - 1].flags & 1)))) && things[j - 26] == 0 && rooms[j - 26] & 63) c[cn++] = j - 26;
                        else if (things[j] >= 0x32 && !things[j - 1] && rooms[j - 1] & 63) c[cn++] = j - 1;
                    if (cn) i = c[roll(cn)];
                }
                heroes[hero].x = M[0xA701 + 26 * hero + 1] = i % 26; heroes[hero].y = M[0xA701 + 26 * hero + 2] = i / 26;
                click_cell(20, 21); hero_command(DO_DOORS);
                compare();
                if (bad) { printf("hero %d put at %d,%d\n", hero, i % 26, i / 26); return 1; }
                tape_n = tape_at = 0;
            }
            if (seed == 99) {       /* the two deaths that change the quest */
                int b = -1, x, y;
                for (i = 0; i < 32; ++i) if (monsters[i].type == (q == 9 ? 14 : 10)) b = i;
                if (b >= 0 && monsters[b].here) {
                    x = monsters[b].x; y = monsters[b].y;
                    for (i = 0; i < 4; ++i) {
                        static const int ax[] = { 0, 1, 0, -1 }, ay_[] = { -1, 0, 1, 0 };
                        int s = (y + ay_[i]) * 26 + x + ax[i];
                        if (!things[s] && (rooms[s] & 63) == (rooms[y * 26 + x] & 63)) { heroes[hero].x = M[0xA701 + 26 * hero + 1] = s % 26; heroes[hero].y = M[0xA701 + 26 * hero + 2] = s / 26; break; }
                    }
                    M[0xA701 + 26 * hero + 13] = heroes[hero].artefacts = 16; M[0xA701 + 26 * hero + 18] = heroes[hero].artefact = 16; M[0xA701 + 26 * hero + 17] = heroes[hero].weapon = 0;
                    click_cell(20, 21); hero_command(DO_DOORS); compare(); if (bad) return 1;
                    rnd_n = 1; rnd[0] = 4;          /* every die the same: a skull */
                    memset(&plan, 0, sizeof plan); plan.monster = b + 1; plan.x = x; plan.y = y; asked_monster = 0; tape_n = tape_at = 0; story_n = 0;
                    w = click_cell(30, 18); w = click_map(x, y); if (w == 0x8C2E) w = click_cell(11, 5);
                    hero_command(DO_FIGHT); compare();
                    printf("boss %d at %d,%d:%s here %d won %d/%d stairs %02X %02X, %s\n", b, x, y, story, monsters[b].here, M[0x9866], won, M[0x66C4], things[7 * 26 + 14], bad ? "DIFFERENT" : "equal");
                    return bad;
                }
            }
            for (t = 0; !over; ++t) {
                hero_t *h = heroes + hero;
                memset(&plan, 0, sizeof plan); plan.list = -1; asked_monster = 0;
                story_n = 0; *story = 0; tape_n = tape_at = 0;
                before = hero;
                cmd = t > 14 + roll(8) ? DO_END : roll(20) < 13 ? DO_LEFT + roll(5) : DO_DOORS + roll(6);
                if (cmd == DO_SEARCH && done & ACTED) cmd = DO_DOORS;
                if (cmd == DO_FIGHT && done & ACTED) cmd = DO_DOORS;
                if (cmd == DO_FIGHT) {
                    int c[32], cn = 0;
                    for (i = 0; i < 494; ++i) if (visible(i) && M[0x6600 + i] && M[0x6600 + i] <= 32) c[cn++] = i;
                    if (cn) { i = c[roll(cn)]; plan.x = i % 26; plan.y = i / 26; plan.monster = M[0x6600 + i]; }
                }
                if (cmd == DO_THINGS) {
                    static const int lists[] = { LIST_POTIONS, LIST_ARTEFACTS, LIST_WEAPONS, LIST_SPELLS, LIST_ARMOUR, LIST_TOOLKIT };
                    plan.list = lists[roll(6)]; plan.row = roll(5);
                    if (hero == 3 && plan.list == LIST_ARMOUR) plan.list = LIST_SPELLS;
                    if (hero < 2 && plan.list == LIST_SPELLS) plan.list = LIST_WEAPONS;
                    if (hero == 3 && plan.list == LIST_WEAPONS) plan.row = 0;
                    if (hero == 2 && plan.list == LIST_SPELLS) plan.row %= 3;
                    if (plan.list == LIST_ARMOUR) plan.row %= 4;
                }
                if (cmd == DO_SEARCH) plan.what = 1 + roll(2);
                plan.square = walk_square = roll(52);
                switch (cmd) {      /* the original first: its dice are the tape */
                case DO_LEFT: click_cell(22, 20); break;
                case DO_RIGHT: click_cell(24, 21); break;
                case DO_UP: click_cell(24, 20); break;
                case DO_DOWN: click_cell(22, 21); break;
                case DO_WALK: {
                    int py = F_game[0xC05C + 2 * walk_square] + 12, px = F_game[0xC05D + 2 * walk_square] + 0x24, j, best = 999, at = 0, ix;
                    if (px > 252) px = 252;
                    if (py > 174) py = 174;
                    for (j = 0; j < 10; ++j) { const u8 *c = F_game + 0xB105 + 6 * j; int ex = (px - 12 & 255) >> 3, ey = (py - 2) >> 3; if (ex >= c[0] && ex < c[1] && ey >= c[2] && ey < c[3]) at = 1; }
                    if (at) { cmd = DO_NOTHING; break; }
                    for (j = 0; j < 52; ++j) { int a = F_game[0xC05D + 2 * j] + 0x24 & 255, b = F_game[0xC05C + 2 * j] + 12 & 255; a = abs(a - px) >> 1; b = abs(b - py); a = (a + b & 255) >> 1; if (a <= best) best = a, at = j; }
                    walk_square = at;
                    click(px, py); break; }
                case DO_DOORS: click_cell(20, 21); break;
                case DO_END: click_cell(10, 21); break;
                case DO_MAP: if (click_cell(30, 20) == 0x765F) click(60, 60); break;
                case DO_SEARCH:
                    if (click_cell(27, 21)) click_cell(12, plan.what == 1 ? 13 : 14);
                    break;
                case DO_FIGHT:
                    w = click_cell(30, 18);
                    if (w != 0x72AB) { printf("no map for the fight: %04X\n", w); return 1; }
                    w = plan.monster ? click_map(plan.x, plan.y) : click_cell(24, 21);
                    if (w == 0x8C2E) w = click_cell(11, 5);
                    if (w == 0x72AB) w = click_cell(24, 21);
                    break;
                case DO_THINGS: {
                    static const int px[] = { 2, 16, 2, 16, 16, 16 }, py[] = { 1, 1, 10, 8, 13, 18 };
                    int x = px[plan.list], y = py[plan.list];
                    w = click_cell(27, 19);
                    if (w != 0x77CA) { printf("no page of things: %04X\n", w); return 1; }
                    if (plan.list == LIST_TOOLKIT) x = 5, y = 18;
                    w = click_cell(x, y + (plan.list == LIST_TOOLKIT ? 0 : plan.row));
                    if (w == 0x7813) {
                        /* a target */
                        int c[600], cn = 0, sp = M[0xA701 + 26 * hero + 22], who = F_game[0x7AA4 + sp - 1];
                        for (i = 0; i < 494; ++i) {
                            int th = M[0x6600 + i];
                            if (!visible(i)) continue;
                            if (who & 2 && th && th <= 32) c[cn++] = i, c[cn++] = i;
                            if (who & 1) for (k = 0; k < 4; ++k) if (heroes[k].here && heroes[k].x == i % 26 && heroes[k].y == i / 26 && (!th || (th > 0x31 && th < 0x38))) c[cn++] = i;
                        }
                        if (!cn) { printf("no target\n"); return 1; }
                        i = c[roll(cn)]; plan.x = i % 26; plan.y = i / 26;
                        if (M[0x6600 + i] && M[0x6600 + i] <= 32) plan.who = 5, plan.monster = M[0x6600 + i];
                        else for (k = 3; k >= 0; --k) if (heroes[k].here && heroes[k].x == plan.x && heroes[k].y == plan.y) plan.who = k;
                        w = click_map(plan.x, plan.y);
                        if (w == 0x7813) { printf("the target is not taken\n"); return 1; }
                    } else if (w == 0x77CA) {
                        w = click_cell(16, 18);
                        if (w == 0x77CA) w = click(16 * 8 + 12, 18 * 8 + 4);
                    }
                    break; }
                }
                hero_command(cmd);
                ++commands_done;
                if (tape_at != tape_n && cmd != DO_END && !over && !bad) same("dice used", 0, tape_n, tape_at);
                if (short_tape) { printf("the rules want more dice\n"); ++bad; }
                if (!over && cmd != DO_END) {
                    w = settle();
                    compare(); same("moves", 0, M[0xA6A8], moves); same("done", 0, M[0xA6A7], done);
                }
                if (verbose || bad) printf("%4d hero %d %s sq %d what %d list %d row %d who %d mon %d (%d,%d):%s  dice %d/%d at %04X\n", commands_done, before, names[cmd], walk_square, plan.what, plan.list, plan.row, plan.who, plan.monster, plan.x, plan.y, story, tape_at, tape_n, w);
                if (bad) { const u8 *p = M + 0xA701 + 26 * before; printf("     original: "); for (i = 0; i < 26; ++i) printf("%02X ", p[i]); printf("\n     rules at %d,%d sprite %02X moves %d\n", h->x, h->y, h->sprite, moves); return 1; }
                if (commands_done >= n && !over) goto finish;
            }
            /* the dice of a turn that the next hero lost are at the end of the tape: keep them */
            memmove(tape, tape + tape_at, sizeof *tape * (tape_n - tape_at)); tape_n -= tape_at;
        }
        if (gone == 15) break;
        hero = 3; { static u8 last; }
        story_n = 0; *story = 0; tape_at = 0;
        w = settle();
        morcar_play();
        memmove(tape, tape + tape_at, sizeof *tape * (tape_n - tape_at)); tape_n -= tape_at;
        if (verbose) printf("morcar:%s\n", story);
        if (short_tape) { printf("Morcar wants more dice\n"); return 1; }
        ++turn;
        if (gone == 15) break;
    }
finish:
    printf("quest %d seed %d: %d commands, %d rounds, equal%s\n", q, seed, commands_done, turn, gone == 15 ? ", to the end" : "");
    return 0;
}
