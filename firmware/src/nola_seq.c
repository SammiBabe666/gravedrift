/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 3: the sequence the FM-1 starts with (engines.c GB_SCENES[0], DRIFT) and, until something is saved there,
 * pattern A01 of the BANKS (bank_store.c). It is made from Nola Drift's "A Mirror Without a Face" (Two Mirrors Facing, 2026):
 * its low riff, its bell figure and its tempo, set for four of this firmware's sounds. 64 steps of 1/16, four bars. */
#define NOLA_LEN 64u
static const uint8_t NOLA_BELL[4] = {88, 89, 84, 88};       /* the bells: a note a beat, the same four every bar */
static const uint8_t NOLA_RIFF[][3] = {                     /* step, how long, note: the riff; its fourth bar falls */
    {0, 12, 38}, {12, 4, 33}, {16, 16, 36}, {32, 12, 38}, {44, 4, 33}, {48, 8, 36}, {56, 8, 31}};

static void nola_note(step_t *s, uint32_t len, uint32_t a, uint32_t b, uint32_t vel)   /* a and b (0: a alone), held len steps */
{
    uint32_t i;
    s->note[0] = (uint8_t)a;
    s->note[1] = (uint8_t)b;
    s->n = b ? 2u : 1u;
    s->time = ST_NOTE;
    s->vel = (uint8_t)vel;
    for (i = 1; i < len; i++)
        s[i].time = ST_TIE;
}
/* track t's steps into st (NSTEP of them, all written) */
static void nola_steps(step_t *st, uint32_t t)
{
    uint32_t i;
    memset(st, 0, NSTEP * sizeof *st);
    for (i = 0; i < NSTEP; i++)
        st[i].time = ST_REST;
    if (t == 0u) {
        for (i = 0; i < 16u; i++)
            nola_note(&st[i * 4u], 3, NOLA_BELL[i & 3u], 0, i & 3u ? 84 : 98);
        nola_note(&st[62], 2, 91, 0, 60);                   /* (a ghost before it comes round, not every time) */
        step_set_chance(&st[62], 50);
    } else if (t < 3u) {
        for (i = 0; i < NELEM(NOLA_RIFF); i++) {            /* the riff low; over it the haze, two octaves up with its fifth */
            uint32_t n = NOLA_RIFF[i][2];
            nola_note(&st[NOLA_RIFF[i][0]], NOLA_RIFF[i][1], t == 1u ? n : n + 24u, t == 1u ? 0u : n + 31u, t == 1u ? 100 : 76);
        }
    } else {
        for (i = 0; i < NOLA_LEN; i++) {                    /* a bar is 16 steps: a low drum, a slap halfway, the shaker */
            uint32_t b = i % 16u, bar = i / 16u, h = 0;
            if (!b || b == 6u || (b == 11u && (bar & 1u)))
                h |= 1u << DV_KICK;
            if (b == 8u)
                h |= 1u << DV_SNARE;
            if (!(b & 1u))
                h |= 1u << DV_HATC;
            if (!h)
                continue;
            st[i].time = ST_NOTE;
            st[i].hit = (uint8_t)h;
            st[i].vel = (uint8_t)(!b || b == 8u ? 100u : b & 3u ? 56u : 74u);
            if (b == 14u)                                   /* .. which rolls into the next */
                st[i].flags = (uint8_t)((bar == 3u ? 3u : 2u) << SF_RATCH_SH);
        }
    }
}
