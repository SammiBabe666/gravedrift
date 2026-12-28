/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* LUNG (GRAVEDRIFT 4): an old accordion. Every note is three free reeds: a pair tuned a hair apart (MUSE), which beat
 * against each other, and a bigger one an octave down (LOW). All the notes of a track share one pair of arms: they push,
 * turn round (a dip, a catch) and pull. The more notes are held, the sooner the air is gone and the weaker the push; a
 * weak push is quieter, duller and a little flat.
 *
 * REED the slot of the reeds, soft to bright; AIR how long a push lasts; LEAK the hiss of an old bag; PUMP how uneven the
 * arms are (0: a steady push); MUSE the pair's distance (127: ~22 cents); LOW the low reed; BOX the nose of the wooden box;
 * KEYS the buttons' knock. Reeds wake up over ~40 ms, from a little below. Nothing here is sampled. */
static struct { int32_t p, wander; uint32_t ph; } lung[NPART];   /* p: the push, Q15 */
static int32_t lung_nz = 0x1234567;
static void lung_block(track_t *t)
{   /* the squeeze: the arm pushes, turns round (a dip, a catch), pulls; the notes held drain it */
    uint32_t k = (uint32_t)(t - trk), i, held = 0;
    int32_t air = t->p[P_E1], wob = t->p[P_E3], tgt, sw, turn;
    for (i = 0; i < NVOICE; i++)
        held += t->v[i].active && t->v[i].stage && t->v[i].stage < 3u;
    if (held)
        lung[k].ph += 620000u + held * (uint32_t)(127 - air) * 1700u;       /* a push of ~5 s .. 2 s */
    sw = sine_i(lung[k].ph << 1);                                           /* two pushes a turn: half sines */
    sw = sw < 0 ? -sw : sw;
    turn = sw < 7000 ? 7000 - sw : 0;                                      /* the arm turning round */
    lung[k].wander += (int32_t)(noise32(&lung_nz) >> 22) - 512;
    lung[k].wander -= lung[k].wander >> 8;
    tgt = 24000 - (int32_t)held * (127 - air) * 14 + (((sw - 20000) * wob) >> 8) - ((turn * wob) >> 6) + ((lung[k].wander * wob) >> 9);
    tgt = clamp(tgt, 5000, 32767);
    lung[k].p += (tgt - lung[k].p) >> 5;
}
static uint32_t lung_hash(uint32_t n, uint32_t r) { n = (n * 7u + r * 131u + 17u) * 2654435761u; return n ^ n >> 15; }
static void lung_note_on(track_t *t, voice_t *v)
{
    uint32_t i;
    (void)t;
    if (!v->env && !v->env_out)
        for (i = 0; i < 7u; i++)
            v->s[i] = 0;
    v->s[4] = 32767;                                                     /* asleep */
    v->s[5] = 32767;                                                     /* the key's wood */
}
static void lung_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{   /* three free reeds a note: a pair tuned a hair apart (MUSE), and a big one an octave down (LOW) */
    const int16_t *p = t->p;
    uint32_t k = (uint32_t)(t - trk), i, r, inc[3], pw;
    int32_t w = lung[k].p, low = 32767 - w, nst = lung_nz, leak = p[P_E2], lo = p[P_E5];
    int32_t b1 = v->s[0], b2 = v->s[1], c1 = v->s[2], c2 = v->s[3], sp = v->s[4], kn = v->s[5], lvl, dl;
    tsvf_t f, bx;
    for (r = 0; r < 3u; r++) {
        int32_t d = (int32_t)(lung_hash(v->note, r) & 255u) - 128;          /* no reed is filed true */
        d = (d * 3 >> 7) + (r == 0u ? -(p[P_E4] * 22 >> 7) : r == 1u ? p[P_E4] * 30 >> 7 : 0);
        d -= (low * 14) >> 15;                                             /* a weak push: a little flat .. */
        d -= (sp >> 9) * 3 >> 2;                                           /* .. and a reed that is waking up */
        inc[r] = r == 2u ? m->inc >> 1 : m->inc;
        inc[r] += (uint32_t)((int32_t)(inc[r] >> 12) * d);
    }
    pw = (uint32_t)(14000 + (127 - p[P_E0]) * 120) << 16;                  /* the reed's slot: thin is bright */
    lvl = v->s[6];
    dl = (((6000 + ((w * 26000) >> 15)) * (32767 - sp) >> 15) - lvl) / (int32_t)n;
    tsvf_coef(&f, clamp((50 << 8) + p[P_E0] * 90 + ((w * (22 << 8)) >> 15) + ((v->pitch_cur - 60 * 16) * 6), 20 << 8, 122 << 8), 18);
    tsvf_coef(&bx, 76 << 8, 70);                                           /* the box: ~1.3 kHz, its nose */
    for (i = 0; i < n; i++) {
        int32_t nz = (int32_t)(noise32(&nst) >> 17) - 16384, x, v1, v3;
        x = osc_pulse(v->ph[0], inc[0], pw) + osc_pulse(v->ph[1], inc[1], pw);
        x = (x * 5 >> 3) + ((osc_pulse(v->ph[2], inc[2], pw - (pw >> 2)) * lo) >> 7);
        x += (nz * leak) >> 9;
        x >>= 1;
        x = tsvf_lp(&f, x, &b1, &b2);
        v3 = x - c2;
        v1 = (bx.a1 * c1 + bx.a2 * v3) >> 13;
        c2 = clamp(c2 + 2 * ((bx.a2 * c1 + bx.a3 * v3) >> 13), -150000, 150000);
        c1 = clamp(2 * v1 - c1, -150000, 150000);
        x += (v1 * p[P_E6]) >> 7;
        x = mulq15(clamp(x, -60000, 60000), lvl);
        lvl += dl;
        x += (nz * leak) >> 13;                                            /* the bag itself */
        if (kn > 40) {                                                     /* the button */
            x += (mulq15(sine_i((uint32_t)(32767 - kn) * 14000u) + (nz >> 1), kn) * p[P_E7]) >> 9;
            kn -= (kn >> 7) + 1;
        }
        v->ph[0] += inc[0];
        v->ph[1] += inc[1];
        v->ph[2] += inc[2];
        out[i] += voice_amp(soft_knee(x, 20000), m, i) << 1;
    }
    sp -= (sp * 7 >> 8) + 1;                                               /* awake in ~40 ms */
    v->s[4] = sp < 0 ? 0 : sp;
    lung_nz = nst;
    v->s[0] = b1; v->s[1] = b2; v->s[2] = c1; v->s[3] = c2; v->s[5] = kn; v->s[6] = lvl;
}
static const preset_t LUNG_PRESETS[] = {
    /* name, {REED, AIR, LEAK, PUMP, MUSE, LOW, BOX, KEYS}, {A D S R}, fenv, mono */
    {"PARLOR", {46, 90, 14, 60, 40, 30, 40, 24}, {16, 64, 127, 38}, 0, 0, FX(0, 20, 0, 86), PAT(5)},
    {"CARNIVAL", {84, 70, 20, 80, 110, 40, 60, 30}, {12, 64, 127, 36}, 0, 0, FX(0, 20, 0, 86), PAT(3)},
};

static const engine_t ENG_LUNG = {
    .name = "LUNG",
    .page_title = {"WIND", "REEDS"},
    .edit = {
        {"REED", F_PCT, 0, 127, 46, 0, 0},
        {"AIR", F_PCT, 0, 127, 90, 0, 0},
        {"LEAK", F_PCT, 0, 127, 14, 0, 0},
        {"PUMP", F_PCT, 0, 127, 60, 0, 0},
        {"MUSE", F_PCT, 0, 127, 40, 0, 0},
        {"LOW", F_PCT, 0, 127, 30, 0, 0},
        {"BOX", F_PCT, 0, 127, 40, 0, 0},
        {"KEYS", F_PCT, 0, 127, 24, 0, 0},
    },
    .presets = LUNG_PRESETS,
    .npresets = NELEM(LUNG_PRESETS),
    .note_on = lung_note_on,
    .render = lung_render,
    .block = lung_block,
    .knob = {P_E0, P_E4, P_E3, P_E2},
    .poly = 6,
};
