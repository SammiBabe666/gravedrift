/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.4.2: even levels. Every factory sound was as loud as it came out, 29 dB between LUTE and MONKS, and four
 * voices at the mixer's start ran into the limiter. Now each sound has a trim of its own, in half dB, that brings them
 * all to one loudness (about the middle of what they were, so TAPE, BLOOM and the ambience meet the same level as before);
 * the room for four voices together is taken at MASTER (HEADROOM, fx.c); and the mixer reads 0 dB where a voice starts
 * (LEVEL 104, the default it always was). The trim is no parameter: it goes with the sound's engine and preset number.
 * Measured (LUFS: the loudest 0.4 s and 0.1 s, notes and chords, three octaves) at LEVEL 104, MASTER full; the target
 * -17 with the peaks under -2 dBFS. tests/levels_test.c measures them again and fails when a sound strays.
 * What is saved stays as it was: a project's LEVELs load as they were set (the mixer's numbers read 4 dB higher than
 * before: 0 dB was 112), and nothing in a store changed. */
#ifndef GB_EVEN
#define GB_EVEN 1                                       /* 0 (tests only): no trims, no HEADROOM: the sound of 4.4.1, bit for bit */
#endif
#define HEADROOM (GB_EVEN ? 2 : 0)                      /* MASTER full is 12 dB under the mix: four voices at 0 dB fit */
#define LEVEL_0DB 104                                   /* params.c P_LEVEL's default: 0 dB on the mixer */
#define LEVEL_GAIN_MAX 32767                            /* Q12, +18 dB: (8 loud voices >> 2) x this fits 32 bits */
static const int8_t TRIM_ANALOG[] = {2, -2, 14, -6, 18, 5, -1, 10, 12, 1, -8, -8, -1, -7, 2, 8, 2};
static const int8_t TRIM_PHASE[] = {-10, -16, -10, 17, 11, 3, -13};
static const int8_t TRIM_LOFI[] = {4, 19, 0, 15, 5, 1, -2, -1, -5};
static const int8_t TRIM_SAMPLE[] = {-2, -2, -4, -5, -3, 5, -16, -5, -1, 2, 9, -3, -8, -4, -11, 4, -5, -9, 1, -10, -10, -17};
static const int8_t TRIM_VOICE[] = {-16, -7, 0, -1, -21, -20, 8, -20, -23};
static const int8_t TRIM_TRIO[] = {19, 0, -5, 21, -2, -2, -2, -8, 5, 6};
static const int8_t TRIM_WHEEL[] = {3, 6, 2, 5, 1, 6, -5, -2, 5, -2};
static const int8_t TRIM_GRAIN[] = {11, 17, 11, 7, 7, 9};
static const int8_t TRIM_PHYS[] = {8, 16, 32, 26, 25, 13, 6, 10, 31, 36, 30, 17, 5, 2};
static const int8_t TRIM_NOISE[] = {10, 12, 12, 16, 14, 25};
static const int8_t TRIM_FM6[] = {0, 12, 18, 8, 8, 24, 15, 18, 6, 11, 8, 5, 11, 3, 14};
static const int8_t TRIM_GURDY[] = {5, 0, 6, 1, 4, 2};
static const int8_t TRIM_LUNG[] = {5, 7};
static const int8_t TRIM_BONE[] = {-6, -10, -12};
static const int8_t TRIM_GLASS[] = {-12, -11, -6};
static const struct { const int8_t *t; uint8_t n; } TRIMS[NENGINES] = {
    [0] = {TRIM_ANALOG, sizeof TRIM_ANALOG},
    [2] = {TRIM_PHASE, sizeof TRIM_PHASE},
    [3] = {TRIM_LOFI, sizeof TRIM_LOFI},
    [4] = {TRIM_SAMPLE, sizeof TRIM_SAMPLE},
    [5] = {TRIM_VOICE, sizeof TRIM_VOICE},
    [6] = {TRIM_TRIO, sizeof TRIM_TRIO},
    [7] = {TRIM_WHEEL, sizeof TRIM_WHEEL},
    [8] = {TRIM_GRAIN, sizeof TRIM_GRAIN},
    [9] = {TRIM_PHYS, sizeof TRIM_PHYS},
    [11] = {TRIM_NOISE, sizeof TRIM_NOISE},
    [12] = {TRIM_FM6, sizeof TRIM_FM6},
    [14] = {TRIM_GURDY, sizeof TRIM_GURDY},
    [15] = {TRIM_LUNG, sizeof TRIM_LUNG},
    [16] = {TRIM_BONE, sizeof TRIM_BONE},
    [17] = {TRIM_GLASS, sizeof TRIM_GLASS},
};
/* the trim of preset k of engine e with EDIT 1 at e0, half dB. SAMPLE's SET and PHYS's MODEL are the instrument itself (a
 * knob of HOME): turned to another, the trim is that of the first preset that plays it */
static int32_t trim_of(uint32_t e, uint32_t k, int32_t e0)
{
    const engine_t *en = ENGINES[e % NENGINES];
    uint32_t i;
    if (!GB_EVEN || k >= TRIMS[e % NENGINES].n)
        return 0;
    if ((e == ENGI_SAMPLE || e == ENGI_PHYS) && en->presets[k].e[0] != e0)
        for (i = 0; i < en->npresets; i++)
            if (en->presets[i].e[0] == e0) {
                k = i;
                break;
            }
    return TRIMS[e % NENGINES].t[k];
}
/* LEVEL lv (0..127) with a trim: the gain, Q12. A track's trim is taken when its engine is (voice.c engine_block): a sound
 * still fading keeps its own; within an engine it glides, 2 dB a block */
static int32_t level_gain(int32_t trim, int32_t lv)
{
    int32_t g, up = 0;
    lv &= 127;
    if (!lv)
        return 0;                                       /* OFF */
    lv += trim;
    for (; lv > 127; lv -= 12)                          /* past the table: 12 steps are 6 dB */
        up++;
    g = (int32_t)LEVEL_Q12[lv < 1 ? 1 : lv] << up;
    return g > LEVEL_GAIN_MAX ? LEVEL_GAIN_MAX : g;
}
/* the preset of engine e whose EDIT values are nearest to p[0..7]: what a user preset, which names none, is trimmed as */
static uint32_t preset_near(uint32_t e, const int16_t *p)
{
    const engine_t *en = ENGINES[e % NENGINES];
    uint32_t k, i, best = 0, bd = ~0u;
    for (k = 0; k < en->npresets; k++) {
        uint32_t d = 0;
        for (i = 0; i < 8u; i++) {
            int32_t x = p[i] - en->presets[k].e[i];
            d += (uint32_t)(x < 0 ? -x : x) * (en->edit[i].names ? 64u : 1u);   /* (a list, the SET or the MODEL: first) */
        }
        if (d < bd) {
            bd = d;
            best = k;
        }
    }
    return best;
}
