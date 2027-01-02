/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.4.2: even levels. Every factory sound was as loud as it came out, 29 dB between LUTE and MONKS, and two of the
 * loud ones together distorted. Now each sound has a trim of its own, in half dB, that brings them all to one loudness, about
 * the middle of what they were (so TAPE, BLOOM, the ambience and the click stay in balance; MASTER is as it was), and the mixer reads
 * 0 dB where a voice starts (LEVEL 104, the default it always was). The trim is no parameter: it goes with the sound's engine
 * and preset number. Measured at LEVEL 104 on notes and chords over three
 * octaves: half their energy (LUFS: the loudest 0.4 s and 0.1 s), half their loudness as an ear adds it up over its bands
 * (after Zwicker: a dark sound is quieter than it measures, a buzzing one louder). The target is HURDY GURDY, the share of
 * each set by Nola's ear on headphones, REN ORGAN and STATIC VEIL exactly; the deepest are held 7 dB lower at the most so they
 * do not boom. tests/levels_test.c measures them again and fails when a sound strays.
 *
 * What is saved stays as it was: a project's LEVELs load as they were set (the mixer's numbers read 4 dB higher than
 * before: 0 dB was 112), and nothing in a store changed. The mixer of the last session goes to 0 dB once (project.c
 * levels_once). */
#ifndef GB_EVEN
#define GB_EVEN 1                                       /* 0 (tests only): no trims: the sound of 4.4.1, bit for bit */
#endif
#define LEVEL_0DB 104                                   /* params.c P_LEVEL's default: 0 dB on the mixer */
#define GB_MIG_LEVELS 8u                                /* favorites.factory[15][28], as settings_persist.c's GB_MIG_*: done */
#define LEVEL_GAIN_MAX 32767                            /* Q12, +18 dB: (8 loud voices >> 2) x this fits 32 bits */
static const int8_t TRIM_ANALOG[] = {-2, 8, 10, -3, 14, 1, 5, 23, 8, -3, -7, -6, 12, 1, 5, 21, 19};
static const int8_t TRIM_PHASE[] = {-14, -20, -4, 13, 20, -1, -3};
static const int8_t TRIM_LOFI[] = {0, 15, -4, 11, 1, 9, -6, 10, -4};
static const int8_t TRIM_SAMPLE[] = {-6, -6, -1, -1, -7, -1, -6, -1, 8, 3, 7, -2, -2, 2, -1, 1, -5, -4, -3, -2, 0, -2};
static const int8_t TRIM_VOICE[] = {-14, -11, 9, -5, -14, -16, 9, -9, -17};
static const int8_t TRIM_TRIO[] = {15, -4, -6, 17, -9, 0, -1, -5, -1, 14};
static const int8_t TRIM_WHEEL[] = {-1, 2, -2, 18, -3, 15, -7, 4, 18, 10};
static const int8_t TRIM_GRAIN[] = {14, 16, 17, 3, 7, 15};
static const int8_t TRIM_PHYS[] = {4, 21, 28, 22, 21, 9, 2, 6, 36, 36, 29, 18, 3, 3};
static const int8_t TRIM_NOISE[] = {6, 8, 8, 12, 9, 25};
static const int8_t TRIM_FM6[] = {-4, 10, 14, 4, 22, 20, 11, 14, 19, 18, 18, 18, 24, 10, 26};
static const int8_t TRIM_GURDY[] = {1, -2, 0, -3, 3, -3, 2};
static const int8_t TRIM_LUNG[] = {6, 4};
static const int8_t TRIM_BONE[] = {6, -1, -3};
static const int8_t TRIM_GLASS[] = {1, 1, 2};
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
 * still fading keeps its own; within an engine it glides, 2 dB a block, while
 * something sounds */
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
