/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* BONE FLUTE (GRAVEDRIFT 4): a small pipe of bone. It has a low voice and a high one (an octave and a little up: bone is not a
 * perfect pipe) that fight over the same breath. Each is an oscillator whose level grows with the breath and is held down by
 * the other's. The low one wins on a soft breath; a hard or a shaky one lets the high one in, and the note cracks, jumps,
 * and falls back when the breath does. It is never quite the same twice.
 *
 * BLOW the breath (the velocity and the envelope move it too); AIR the wind round the note; CRAK how easily the high voice
 * takes over; SHAK an unsteady breath; BONE the tone, hollow to reedy; SLID the slide up into a note; SPIT the hiss it
 * starts with. Nothing here is sampled. */
static int32_t bone_nz = 0x7654321;
static void bone_note_on(track_t *t, voice_t *v)
{
    uint32_t i, r = noise32(&bone_nz);
    if (!v->env && !v->env_out) {
        for (i = 0; i < 7u; i++)
            v->s[i] = 0;
        v->s[0] = 300;
        v->ph[0] = v->ph[1] = v->ph[2] = 0;
    }
    v->s[3] = 32767;                                       /* the spit, and the slide up */
    v->s[6] = 0;
    if ((r >> 25) < (uint32_t)t->p[P_E2] * 3u / 4u) {      /* a crack at the start: the high register first */
        v->s[1] = 9000 + (int32_t)(r >> 8 & 8191u);
        v->s[0] >>= 2;
    }
}
static void bone_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t a0 = v->s[0], a1 = v->s[1], sp = v->s[3], b1 = v->s[4], b2 = v->s[5], gust = v->s[6], nst = bone_nz;
    int32_t P, g0, g1, q0, q1, q2, e0, e1, d0, d1, air = p[P_E1], bone = p[P_E4], tr, bend;
    uint32_t i, inc, i1;
    tsvf_t br;
    /* the breath: BLOW, the velocity, the envelope, a hand that shakes, gusts */
    gust += (int32_t)(noise32(&nst) >> 21) - 1024;
    gust -= gust >> 8;
    v->ph[2] += 34000000u + (uint32_t)(gust * 700);                       /* ~5.5 Hz, not even */
    tr = sine_i(v->ph[2]);
    P = 7000 + p[P_E0] * 170 + (v->vel - 90) * 90;
    P = mulq15(P, 8000 + ((m->envq15 * 3) >> 2));
    P += ((tr * p[P_E3]) >> 11) + ((gust * p[P_E3]) >> 8);
    P = clamp(P, 500, 40000);
    /* the registers: growth less their own level and the others' (Q15 per block) */
    g0 = P - (a0 * 5 >> 3) - (a1 * 9 >> 3);
    g1 = (P - 26000 + p[P_E2] * 150) * 2 - (a1 * 5 >> 3) - (a0 * 5 >> 3);
    e0 = clamp(a0 + mulq15(mulq15(a0 + 200, g0), 5200), 60, 32000);
    e1 = clamp(a1 + mulq15(mulq15(a1 + 60, g1), 6200), 0, 32000);
    d0 = (e0 - a0) / (int32_t)n;
    d1 = (e1 - a1) / (int32_t)n;
    bend = -((sp >> 8) * (sp >> 8) * p[P_E5] >> 14)                        /* SLID: from below */
         + ((P - 18000) >> 9) + ((tr * p[P_E3]) >> 18) + ((gust * p[P_E3]) >> 15);   /* more breath, a little sharp */
    inc = m->inc + (uint32_t)((int32_t)(m->inc >> 12) * bend);
    i1 = inc * 2u + (inc >> 8) * 5u;                                      /* bone is not a perfect pipe */
    tsvf_coef(&br, clamp((v->pitch_cur >> 4) + (e1 > e0 ? 12 : 0) + 3, 0, 126) << 8, 112);
    q0 = 60 + bone / 2; q1 = bone; q2 = bone > 50 ? bone - 50 : 0;
    for (i = 0; i < n; i++) {
        int32_t nz = (int32_t)(noise32(&nst) >> 17) - 16384, x, v1, v3, in;
        uint32_t h = v->ph[0];
        a0 += d0; a1 += d1;
        x = mulq15(sine_i(h) + ((sine_i(h * 2u) * q0) >> 10) + ((sine_i(h * 3u) * q1) >> 9) + ((sine_i(h * 5u) * q2) >> 10), a0);
        x += mulq15(sine_i(v->ph[1]) + ((sine_i(v->ph[1] * 2u) * q1) >> 10), a1);
        in = mulq15(nz, (P >> 1) + (sp >> 1));                            /* the breath across the hole */
        v3 = in - b2;
        v1 = (br.a1 * b1 + br.a2 * v3) >> 13;
        b2 = clamp(b2 + 2 * ((br.a2 * b1 + br.a3 * v3) >> 13), -150000, 150000);
        b1 = clamp(2 * v1 - b1, -150000, 150000);
        x += (v1 * air) >> 6;
        x += (in * air) >> 9;
        x += (mulq15(in, sp) * p[P_E6]) >> 8;
        sp -= (sp >> 11) + 1;
        sp = sp < 0 ? 0 : sp;
        v->ph[0] += inc;
        v->ph[1] += i1;
        x = soft_knee(clamp(x, -90000, 90000), 21000);
        out[i] += voice_amp(x, m, i) << 1;
    }
    bone_nz = nst;
    v->s[0] = e0; v->s[1] = e1; v->s[3] = sp; v->s[4] = b1; v->s[5] = b2; v->s[6] = gust;
}
static const preset_t BONE_PRESETS[] = {
    /* name, {BLOW, AIR, CRAK, SHAK, BONE, SLID, SPIT, -}, {A D S R}, fenv, mono */
    {"LONELY BONE", {34, 46, 8, 26, 24, 46, 50, 0}, {44, 90, 116, 74}, 0, 1, FX(0, 0, 14, 96), PAT(4)},
    {"BONE BREATH", {44, 118, 30, 60, 14, 60, 100, 0}, {36, 90, 112, 78}, 0, 1, FX(0, 0, 14, 96), PAT(4)},
    {"CRACKED BONE", {52, 84, 100, 90, 46, 60, 80, 0}, {16, 90, 112, 66}, 0, 1, FX(0, 0, 14, 96), PAT(4)},
};

static const engine_t ENG_BONE = {
    .name = "BONE",
    .page_title = {"BREATH", "BONE"},
    .edit = {
        {"BLOW", F_PCT, 0, 127, 34, 0, 0},
        {"AIR", F_PCT, 0, 127, 46, 0, 0},
        {"CRAK", F_PCT, 0, 127, 8, 0, 0},
        {"SHAK", F_PCT, 0, 127, 26, 0, 0},
        {"BONE", F_PCT, 0, 127, 24, 0, 0},
        {"SLID", F_PCT, 0, 127, 46, 0, 0},
        {"SPIT", F_PCT, 0, 127, 50, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
    },
    .presets = BONE_PRESETS,
    .npresets = NELEM(BONE_PRESETS),
    .note_on = bone_note_on,
    .render = bone_render,
    .knob = {P_E0, P_E1, P_E2, P_E3},
    .poly = 3,
};
