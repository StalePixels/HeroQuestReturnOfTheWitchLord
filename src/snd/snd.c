/* The original's tunes and effects, from its own data. docs/map.md has the format.
 * The tune is on the first AY and the effects are on the second, so both can play. */
#include <stdint.h>
#include "snd.h"

#ifdef HOST
extern uint8_t snd_memory[65536];
#define R(a) snd_memory[(uint16_t)(a)]
void ay_out(uint8_t chip, uint8_t reg, uint8_t v);
extern volatile uint8_t effect_asked, tune_asked;
#else
#include <z80.h>
#include "game.h"
/* The bank from 0xC000 on is in MMU7. All of the sound is in its first 8K. */
#define R(a) (*(const uint8_t *)((a) + 0x2000))

static void ay_out(uint8_t chip, uint8_t reg, uint8_t v)
{
    z80_outp(0xFFFD, chip);
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, v);
}
#endif

#define TUNE_CHIP 0xFF
#define EFFECT_CHIP 0xFE
#define TUNES 0xC000
#define EFFECTS 0xC002
#define INSTRUMENTS 0xC004
#define PERIODS 0xDC08
#define NOISES 0xDCC8
#define BENDS 0xDD28            /* how deep a vibrato is, by note */

static uint16_t word(uint16_t a)
{
    return R(a) | (uint16_t)R(a + 1) << 8;
}

/* The tunes lose the top bit of a note here, and the effects do not. */
static uint16_t period_of(uint8_t note)
{
    return word(PERIODS + (uint8_t)(2 * note));
}

/* ---- tunes */
#define VIBRATO_WAITS 1
#define VIBRATO 2
#define SLIDES 1
#define SLIDES_DOWN 2           /* to a higher period */

typedef struct {
    uint16_t at;                /* in its pattern */
    uint16_t order, order_at;   /* its list of patterns */
    uint8_t stack[24], sp;      /* loops and calls */
    uint8_t length, left, transpose, loudest;
    uint8_t note, base_note;    /* base_note: of the noise */
    uint16_t period, out;       /* as it is, and with the vibrato */
    uint8_t volume, noise;
    uint16_t envelope, envelope_at;
    uint8_t envelope_on, envelope_wait;
    uint16_t notes, notes_at;   /* the run of notes of the instrument */
    uint8_t notes_on;
    uint16_t hiss, hiss_at;     /* and that of noises */
    uint8_t hiss_on;
    uint8_t burst, burst_length, burst_left, burst_noise;
    uint8_t bends, bend, bend_wait, bend_waits, bend_depth, bend_now, bend_speed, bend_left, bend_side;
    uint8_t slide, slide_wait;
    uint16_t slide_step, slide_to;
} voice_t;

static voice_t voices[3];
static uint8_t playing, speed, beat, mixer, fade, fade_volume;
static voice_t *v;
static uint8_t tone_bit, noise_bit;

static void push(uint8_t b)
{
    v->stack[--v->sp] = b;
}

static uint16_t stack_word(uint8_t n)
{
    return v->stack[v->sp + n] | (uint16_t)v->stack[v->sp + n + 1] << 8;
}

static void instrument(uint8_t n)
{
    uint16_t a = word(word(INSTRUMENTS) + 2 * n), p;
    uint8_t b;

    v->burst = 0;
    if (!word(a + 6) && word(a)) {
        v->burst = 1;
        v->burst_length = v->burst_left = R(a);
        v->noise = v->burst_noise = R(NOISES + R(a + 1));
        mixer &= ~noise_bit;
    }
    v->bends = 0;
    if (word(a + 2)) {
        v->bends = 1;
        v->bend = VIBRATO_WAITS;
        b = R(a + 2);
        v->bend_speed = v->bend_left = b & 15;
        v->bend_depth = b >> 4;
        v->bend_waits = v->bend_wait = R(a + 3);
        v->bend_side = 0;
    }
    p = word(a + 4);
    v->notes_on = 0;
    if (p) {
        v->notes = v->notes_at = p;
        v->notes_on = 1;
        mixer &= ~tone_bit;
    } else
        mixer |= tone_bit;
    p = word(a + 6);
    v->hiss_on = 0;
    if (p) {
        v->hiss = v->hiss_at = p;
        v->hiss_on = 1;
        mixer &= ~noise_bit;
    } else if (!v->burst)
        mixer |= noise_bit;
    p = word(a + 8);
    v->envelope_on = 0;
    if (p) {
        v->envelope = v->envelope_at = p;
        v->envelope_on = 1;
    } else
        v->volume = 0;
}

static void slide(uint8_t how, uint8_t to, uint8_t from)
{
    uint16_t a, b, d;
    uint8_t frames_;

    v->slide |= SLIDES;
    v->slide_wait = (how & 15) * speed;
    frames_ = v->length - (how & 15);
    d = (uint16_t)frames_ * speed;
    a = period_of(from + v->transpose);
    b = period_of(to + v->transpose);
    v->slide_to = b;
    v->slide &= ~SLIDES_DOWN;
    if (a < b) {
        v->slide |= SLIDES_DOWN;
        a = b - a;
    } else
        a -= b;
    if (!a)
        a = 1;
    a = d ? a / d : 0xFFFF;
    if (!a)
        a = 1;
    a *= 16 - (how >> 4);
    v->slide_step = v->slide & SLIDES_DOWN ? a : (uint16_t)-a;
}

static void note_start(uint8_t n)
{
    uint8_t depth, how;

    v->envelope_wait = 0;
    n += v->transpose;
    v->note = n;
    v->period = v->out = period_of(n);
    n &= 127;
    if (v->hiss_on) {
        v->noise = R(NOISES + n);
        v->base_note = n;
    }
    v->left = v->length;
    if (!v->bends)
        return;
    v->bend_side = 0;
    depth = v->bend_depth;
    how = n < 60 ? R(BENDS + n) : 0x42;
    if (how & 15) {
        if (how & 0x80) {
            if (depth >= (how & 15))
                depth = how & 15;
        } else if (how & 0x40)
            depth >>= how & 15;
        else
            depth <<= how & 15;
    }
    v->bend_now = depth;
}

static void note_next(void)
{
    uint8_t c;
    uint16_t p;

    v->envelope_at = v->envelope;
    v->notes_at = v->notes;
    v->hiss_at = v->hiss;
    v->bend_wait = v->bend_waits;
    v->bend = v->bends;
    v->burst_left = v->burst_length;
    if (v->burst) {
        mixer &= ~noise_bit;
        v->noise = v->burst_noise;
    }
    v->slide = 0;
    v->base_note = 0;
    for (;;) {
        c = R(v->at++);
        if (c < 0x60) {
            note_start(c);
            return;
        }
        if (c == 0xFF) {
            p = stack_word(0);
            if (p) {
                v->sp += 2;
                v->at = p;
                continue;
            }
            p = word(v->order_at);
            v->order_at += 2;
            if (!p) {
                v->order_at = v->order + 2;
                p = word(v->order);
            } else if (p == 0xFFFF) {
                playing = 0;
                return;
            }
            v->at = p;
        } else if (c >= 0xF0)
            speed = c - 0xEF;
        else if (c > 0xE0)
            v->loudest = c - 0xE0;
        else if (c == 0xE0) {
            slide(R(v->at), R(v->at + 1), R(v->at + 2));
            c = R(v->at + 2);
            v->at += 3;
            note_start(c);
            return;
        } else if (c >= 0xC0)
            instrument(c - 0xC0);
        else if (c > 0x65)
            v->length = c - 0x7F;
        else if (c == 0x64)
            v->transpose = R(v->at++);
        else if (c == 0x63)
            v->at = word(v->at);
        else if (c == 0x62) {
            p = v->at + 2;
            push(p >> 8);
            push((uint8_t)p);
            v->at = word(v->at);
        } else if (c == 0x61) {
            c = R(v->at++);
            push(v->at >> 8);
            push((uint8_t)v->at);
            push(c);
        } else if (c == 0x60) {
            c = --v->stack[v->sp];
            if (!c || c & 0x80)
                v->sp += 3;
            else
                v->at = stack_word(1);
        }
    }
}

/* What an instrument does with a note, twice in each frame. */
static void shape(void)
{
    uint8_t c;

    if (v->burst) {
        if (!v->burst_left)
            mixer |= noise_bit;
        --v->burst_left;
    }
    if (v->notes_on)
        while ((c = R(v->notes_at)) != 0x80) {
            if (c == 0x81) {
                v->notes_at = v->notes + R(v->notes_at + 1);
                continue;
            }
            ++v->notes_at;
            v->note += c;
            v->period = v->out = period_of(v->note);
            break;
        }
    if (v->hiss_on)
        while ((c = R(v->hiss_at)) != 0x80) {
            if (c == 0x81) {
                v->hiss_at = v->hiss + R(v->hiss_at + 1);
                continue;
            }
            ++v->hiss_at;
            v->base_note += c;
            v->noise = R(NOISES + v->base_note);
            break;
        }
    if (v->bend & VIBRATO) {
        if (v->bend_left)
            --v->bend_left;
        else {
            v->bend_side ^= v->bend_now;
            v->out = v->period - v->bend_side;
            v->bend_left = v->bend_speed;
        }
    }
    if (v->envelope_on) {
        if (v->envelope_wait)
            --v->envelope_wait;
        else {
            c = R(v->envelope_at);
            if (c != 0xFF) {
                v->envelope_wait = c;
                c = R(v->envelope_at + 1);
                v->volume = c < v->loudest ? c : v->loudest;
                v->envelope_at += 2;
            }
        }
    }
}

static void moves_on(void)
{
    uint16_t p;

    if (v->bend & VIBRATO_WAITS) {
        if (v->bend_wait)
            --v->bend_wait;
        else
            v->bend = VIBRATO;
    }
    if (!(v->slide & SLIDES))
        return;
    if (v->slide_wait) {
        --v->slide_wait;
        return;
    }
    p = v->period + v->slide_step;
    if (v->slide & SLIDES_DOWN ? p >= v->slide_to : p < v->slide_to)
        p = v->slide_to;
    v->period = v->out = p;
}

static void voice(uint8_t n)
{
    v = voices + n;
    tone_bit = 1 << n;
    noise_bit = 8 << n;
}

static void tune_silent(void)
{
    uint8_t n;

    playing = 0;
    mixer = 0x3F;
    ay_out(TUNE_CHIP, 7, 0x3F);
    for (n = 8; n < 11; ++n)
        ay_out(TUNE_CHIP, n, 0);
}

static void tune_start(uint8_t n)
{
    uint16_t a = word(word(TUNES) + 2 * n), p;
    uint8_t i;

    tune_silent();
    for (i = 0; i < 3; ++i, a += 2) {
        voice(i);
        p = word(a);
        v->order = p;
        v->at = word(p);
        v->order_at = p + 2;
        v->sp = 22;
        v->stack[22] = v->stack[23] = 0;
        v->envelope_on = v->slide = v->bends = v->bend = v->notes_on = v->hiss_on = v->burst = 0;
        v->left = 0;
        v->length = 1;
        v->loudest = 15;
        v->transpose = 0;
    }
    fade = beat = 0;
    speed = 6;
    playing = 1;
}

static void tune_frame(void)
{
    uint8_t n, a;

    if (!playing)
        return;
    if (fade && !--fade) {
        fade = 5;
        if (!--fade_volume) {
            tune_silent();
            return;
        }
    }
    if (!beat) {
        for (n = 0; n < 3; ++n) {
            voice(n);
            if (!v->left)
                note_next();
            --v->left;
        }
        beat = speed;
    }
    for (n = 0; n < 3; ++n) {
        voice(n);
        moves_on();
        shape();
    }
    --beat;
    if (!playing) {
        tune_silent();
        return;
    }
    for (n = 0; n < 3; ++n) {
        voice(n);
        shape();
    }
    ay_out(TUNE_CHIP, 7, mixer);
    for (n = 0; n < 3; ++n) {
        voice(n);
        a = v->volume;
        if (fade && a >= fade_volume)
            a = fade_volume;
        ay_out(TUNE_CHIP, 8 + n, a);
        ay_out(TUNE_CHIP, 2 * n, (uint8_t)v->out);
        ay_out(TUNE_CHIP, 2 * n + 1, v->out >> 8);
        if (v->hiss_on || (v->burst && v->burst_left))
            ay_out(TUNE_CHIP, 6, v->noise);
    }
}

/* ---- effects: one at a time, a stream for the tone, one for the noise and one for the volume */
static uint8_t fx_on, fx_left, fx_mixer, fx_volume;
static uint16_t tone, tone_at, noise, noise_at, loud_at;
static uint8_t tone_wait, loud_wait, tone_note = 1, noise_note = 1, noise_value = 1, tone_back, noise_back;
/* These three stay from one effect to the next, as in the original. */
static uint8_t tone_bends = 1;  /* 0 notes, 1 a lower period, 2 a higher one */
static uint8_t noise_wait = 1, noise_adds = 2;  /* noise_adds: 0 notes, 1 a higher value, 2 a lower one */
static uint16_t tone_period = 1;

static void effect_start(uint8_t n)
{
    uint16_t a = word(word(EFFECTS) + 2 * n);

    fx_left = R(a + 2);
    tone = tone_at = word(a + 4);
    noise = noise_at = word(a + 6);
    loud_at = word(a + 8);
    tone_wait = loud_wait = tone_back = noise_back = 0;
    fx_mixer = 0x3F;
    if (tone)
        fx_mixer &= ~4;
    if (noise)
        fx_mixer &= ~0x20;
    fx_on = 1;
}

static void effect_silent(void)
{
    fx_on = 0;
    ay_out(EFFECT_CHIP, 7, 0x3F);
    ay_out(EFFECT_CHIP, 10, 0);
}

static void tone_out(void)
{
    ay_out(EFFECT_CHIP, 4, (uint8_t)tone_period);
    ay_out(EFFECT_CHIP, 5, tone_period >> 8);
}

static void tone_frame(void)
{
    uint8_t c;

    if (!tone)
        return;
    if (tone_wait) {
        --tone_wait;
        return;
    }
    for (;;) {
        c = R(tone_at++);
        if (c < 0x80) {
            if (tone_bends) {
                tone_period = tone_bends == 1 ? tone_period - c : tone_period + c;
                tone_out();
                return;
            }
            c = tone_back ? tone_note - c : c + tone_note;
        } else if (c == 0x80)
            c = R(tone_at++);
        else {
            switch (c) {
            case 0x81: case 0x82:
                tone_bends = 0;
                tone_back = c == 0x82;
                break;
            case 0x83: case 0x84:
                tone_bends = c - 0x82;
                break;
            case 0x85:
                tone_wait = R(tone_at++);
                return;
            case 0xFD:
                tone_at = tone + R(tone_at);
                break;
            case 0xFE:
                fx_left = 0;
            case 0xFF:
                tone = 0;
                fx_mixer |= 4;
                return;
            case 0xD0:
                fx_mixer |= 0x20;
                break;
            case 0xD1:
                fx_mixer &= ~4;
                break;
            }
            continue;
        }
        tone_note = c;
        tone_period = word(PERIODS + 2 * (uint16_t)c);
        tone_out();
        return;
    }
}

static void noise_frame(void)
{
    uint8_t c;
    uint16_t p;

    if (!noise)
        return;
    if (noise_wait) {
        --noise_wait;
        return;
    }
    for (;;) {
        p = noise_at;
        c = R(p++);
        /* The original stores the wrong half of its place in the stream here, and only some
         * codes put it right. The sound depends on it. */
        noise_at = (noise_at & 0xFF00) | p >> 8;
        if (c < 0x80) {
            if (noise_adds) {
                noise_value = noise_adds == 1 ? noise_value + c : noise_value - c;
                break;
            }
            noise_note = noise_back ? noise_note - c : noise_note + c;
        } else if (c == 0x80) {
            noise_note = R(p);
            noise_at = p + 1;
        } else {
            switch (c) {
            case 0x81: case 0x82:
                noise_adds = 0;
                noise_back = c == 0x82;
                break;
            case 0x83:
                noise_back = 0;
                tone_bends = 1;         /* also a fault of the original: it means the noise */
                break;
            case 0x84:
                noise_back = 0;
                noise_adds = 1;
                break;
            case 0x85:
                noise_wait = R(p);
                noise_at = p + 1;
                return;
            case 0xFD:
                noise_at = noise + R(p);
                break;
            case 0xFE:
                fx_left = 0;
            case 0xFF:
                noise = 0;
                fx_mixer |= 0x20;
                return;
            case 0xD0:
                fx_mixer |= 0x20;
                break;
            case 0xD1:
                fx_mixer &= ~0x20;
                break;
            }
            continue;
        }
        noise_value = R(NOISES + noise_note);
        break;
    }
    ay_out(EFFECT_CHIP, 6, noise_value);
}

static void effect_frame(void)
{
    uint8_t c;

    if (!fx_on)
        return;
    if (!--fx_left || fx_left == 0xFF) {
        effect_silent();
        return;
    }
    tone_frame();
    noise_frame();
    if (loud_wait)
        --loud_wait;
    else if ((c = R(loud_at)) != 0xFF) {
        loud_wait = c;
        fx_volume = R(loud_at + 1);
        loud_at += 2;
    }
    ay_out(EFFECT_CHIP, 10, fx_volume);
    ay_out(EFFECT_CHIP, 7, fx_mixer);
}

/* ---- */
void snd_setup(void)
{
    tune_silent();
    effect_silent();
}

void snd_frame(void)
{
    uint8_t n = tune_asked;

    if (n != 0xFE) {
        tune_asked = 0xFE;
        if (n == 0xFF)
            tune_silent();
        else
            tune_start(n);
    }
    n = effect_asked;
    if (n != 0xFF) {
        effect_asked = 0xFF;
        effect_start(n);
    }
    tune_frame();
    effect_frame();
}
