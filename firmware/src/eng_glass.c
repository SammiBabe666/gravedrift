/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GLASS: a wet finger on the rim of a wine glass. The glass has two almost equal tones (it is never quite round) which beat;
 * the finger goes round and the tone swells with it; it sticks and slips (the harmonics, the squeak); a chipped one adds
 * the glass's own crooked partials. It wakes slowly and rings on.
 *
 * RUB how fast the finger goes round; WET the squeak of skin on wet glass; RIM the edge of the tone; SHIV how far the two
 * tones are apart, and the hand's shake; CHIP the crooked partials. Nothing here is sampled. */
static int32_t gl_nz = 0x3A5B77;
static void glass_note_on(track_t *t, voice_t *v)
{
    uint32_t i;
    if (!v->env && !v->env_out) { for (i = 0; i < 8u; i++) v->s[i] = 0; v->ph[0] = v->ph[1] = 0; v->ph[2] = (uint32_t)noise32(&gl_nz); }
    v->s[5] = 32767; (void)t;
}
static void glass_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t nst = gl_nz, rub, lev, sq = v->s[5], b1 = v->s[3], b2 = v->s[4], w = v->s[6], g = v->s[0], dg, rim = p[P_E2], chip = p[P_E4], dr;
    uint32_t i, inc = m->inc, i2, c1 = (uint32_t)v->s[1], c2 = (uint32_t)v->s[2], ph0 = v->ph[0], ph1 = v->ph[1];
    tsvf_t f;
    w += (int32_t)(noise32(&nst) >> 22) - 512; w -= w >> 9;                            /* the hand is not even */
    v->ph[2] += 2600000u + (uint32_t)p[P_E0] * 130000u + (uint32_t)(w * 260);           /* the finger: ~0.8 .. 6 Hz */
    rub = sine_i(v->ph[2]);
    lev = 26500 - (((32767 - rub) >> 1) * (10 + p[P_E0] / 3 + p[P_E3] / 5) >> 7) + ((w * p[P_E3]) >> 8);
    dg = ((lev - g) >> 2) * 4 / (int32_t)n;
    dr = p[P_E3];
    inc += (uint32_t)((int32_t)(inc >> 14) * ((rub * dr >> 17) + (w >> 7)));            /* pressing bends it */
    i2 = inc + 9000u + (uint32_t)dr * 900u;                                             /* the second tone: 0.1 .. 1.2 Hz off */
    tsvf_coef(&f, clamp((v->pitch_cur >> 4) + 19, 0, 126) << 8, 118);
    for (i = 0; i < n; i++) {
        uint32_t h = ph0;
        int32_t s0 = sine_i(h), x, nz = (int32_t)(noise32(&nst) >> 17) - 16384, in, v1, v3;
        g += dg;
        x = (s0 * 5 >> 3) + (sine_i(ph1) * 3 >> 3);
        x += ((sine_i(h * 2u) * (6 + rim)) >> 10) + ((sine_i(h * 3u) * rim) >> 10);
        if (chip) {
            x += ((sine_i(c1) * chip) >> 10) + ((sine_i(c2) * chip) >> 11);
            c1 += inc * 2u + (inc >> 2) + (inc >> 4);                                   /* 2.31 */
            c2 += inc * 4u + (inc >> 2);                                                /* 4.25 */
        }
        x = mulq15(x, g);
        in = mulq15(nz, 9000 + (sq >> 1)) + (chip ? (x * chip) >> 11 : 0);               /* skin on wet glass */
        v3 = in - b2; v1 = (f.a1 * b1 + f.a2 * v3) >> 13;
        b2 = clamp(b2 + 2 * ((f.a2 * b1 + f.a3 * v3) >> 13), -150000, 150000);
        b1 = clamp(2 * v1 - b1, -150000, 150000);
        x += mulq15((v1 * p[P_E1]) >> 7, 6000 + (g >> 2) + (sq >> 1));
        sq -= (sq >> 13) + 1; sq = sq < 0 ? 0 : sq;
        ph0 += inc; ph1 += i2;
        x = soft_knee(clamp(x, -90000, 90000), 21000);
        out[i] += voice_amp(x, m, i) << 1;
    }
    v->ph[0] = ph0; v->ph[1] = ph1; v->s[1] = (int32_t)c1; v->s[2] = (int32_t)c2;
    gl_nz = nst; v->s[0] = g; v->s[3] = b1; v->s[4] = b2; v->s[5] = sq; v->s[6] = w;
}
static const preset_t GLASS_PRESETS[] = {
    /* name, {RUB, WET, RIM, SHIV, CHIP, -, -, -}, {A D S R}, fenv, mono */
    {"CLEAR GLASS", {18, 26, 26, 20, 0, 0, 0, 0}, {78, 90, 122, 104}, 0, 0, FX(0, 0, 14, 104), PAT(5)},
    {"SHIVER GLASS", {74, 60, 44, 104, 0, 0, 0, 0}, {74, 90, 122, 106}, 0, 0, FX(0, 34, 20, 112), PAT(5)},
    {"BLACK GLASS", {34, 104, 110, 70, 92, 0, 0, 0}, {82, 90, 122, 100}, 0, 0, FX(22, 0, 20, 108), PAT(5)},
};

static const engine_t ENG_GLASS = {
    .name = "GLASS",
    .page_title = {"RIM", "CHIP"},
    .edit = {
        {"RUB", F_PCT, 0, 127, 18, 0, 0},
        {"WET", F_PCT, 0, 127, 26, 0, 0},
        {"RIM", F_PCT, 0, 127, 26, 0, 0},
        {"SHIV", F_PCT, 0, 127, 20, 0, 0},
        {"CHIP", F_PCT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
    },
    .presets = GLASS_PRESETS,
    .npresets = NELEM(GLASS_PRESETS),
    .note_on = glass_note_on,
    .render = glass_render,
    .knob = {P_E0, P_E1, P_E2, P_E3},
    .poly = 6,
};
