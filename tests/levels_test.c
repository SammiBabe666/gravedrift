/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.4.2: the even levels (src/levels.c). Every factory sound one can pick, at 0 dB: as loud as the others (the
 * loudest 0.4 s and 0.1 s of notes and chords over three octaves, K-weighted; 4/5 of it as headphones or an amp give it, 1/5
 * through a small speaker), within 1.5 dB of HURDY GURDY; four at once at 0 dB with MASTER full: the limiter seldom at work. And the mixer's numbers, OFF, and the preset nearest to a sound. */
#include <math.h>
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
static void check(const char *what, int ok) { printf("%-86s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
static int hidden(uint32_t e, uint32_t k)
{
    uint32_t i;
    const engine_t *n = ENGINES[e];
    if (n->presets == SMP_PRESET_TABLE && k < SMP_NSETS && SMP_SET_ORIG[k] != k)
        return 1;
    for (i = 0; i < NELEM(GB_HIDDEN); i++)
        if (GB_HIDDEN[i].e % NENGINES == e && !strcmp(GB_HIDDEN[i].name, n->presets[k].name))
            return 1;
    return 0;
}
static void fresh(void)
{
    uint32_t i;
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.g[G_BPM] = 72;
    rev_clear();
    hall_clear();
    lim_env = LIM_T;
}
static void notes(track_t *t, int oct, uint32_t n)
{
    static const uint8_t N[4][3] = {{53, 57, 60}, {55, 58, 62}, {50, 53, 57}, {57, 60, 64}};
    uint32_t i, j;
    for (i = 0; i < 16u; i++) {
        uint8_t x[3];
        for (j = 0; j < 3u; j++)
            x[j] = (uint8_t)(N[i / 4u][j] + 12 * oct);
        put_step(t, i, i % 4u ? 0u : n, x, i % 4u ? ST_TIE : ST_NOTE, 0);
    }
    t->p[P_SLEN] = 16;
    t->p[P_SDIV] = 1;
}
#define LEN ((uint32_t)(16 * 30.0 / 72 * FS))
static float *out;
static int32_t lim_top;                                 /* the limiter's most at work */
static double pull;                                     /* the share of the time the limiter takes off over 3 dB */
static void play(uint32_t master)
{
    int32_t o[2 * CTL];
    uint32_t t, i, n = 0, over = 0;
    song.master_q12 = master;
    transport_req = 1;
    lim_top = LIM_T;
    for (t = 0; t + CTL <= LEN; t += CTL, n++) {
        mix_block(o, CTL);
        if (lim_env > lim_top) lim_top = lim_env;
        for (i = 0; i < 2u * CTL; i++)
            out[2u * t + i] = (float)o[i] / 32768.0f * 4096.0f / (float)master;
        over += lim_env > LIM_T * 1.41;
    }
    transport_req = 2;
    mix_block(o, CTL);
    pull = 100.0 * over / n;
}
static double c[2 * 44100 * 8];
static void weigh(int speaker)                          /* out K-weighted (44.1 kHz), squared; speaker: cut under 350 Hz first */
{
    uint32_t i, k, n = LEN / CTL * CTL;
    for (k = 0; k < 2u; k++) {
        double a1 = 0, a2 = 0, b1 = 0, b2 = 0, h1 = 0, h2 = 0, w = tan(M_PI * 350 / FS), q = 1 / (1 + sqrt(2) * w + w * w);
        for (i = 0; i < n; i++) {
            double x = out[2u * i + k], y, z;
            if (speaker) {                              /* (Butterworth, 12 dB/oct) */
                double v = x * q + h1;
                h1 = -2 * x * q - 2 * (w * w - 1) * q * v + h2;
                h2 = x * q - (1 - sqrt(2) * w + w * w) * q * v;
                x = v;
            }
            y = 1.53090959 * x + a1;
            a1 = -2.65116903 * x + 1.66363794 * y + a2;
            a2 = 1.16916686 * x - 0.71238064 * y;
            z = y + b1;
            b1 = -2 * y + 1.98916967 * z + b2;
            b2 = y - 0.98919159 * z;
            c[2u * i + k] = z * z;
        }
    }
}
static double lufs(double p) { return -0.691 + 10 * log10(p + 1e-12); }
static double loud(uint32_t win)                        /* the loudest win samples; 0: the average */
{
    double best = 0, sum = 0;
    uint32_t i, n = LEN / CTL * CTL;
    for (i = 0; i < n; i++) {
        sum += c[2u * i] + c[2u * i + 1u];
        if (win && i >= win)
            sum -= c[2u * (i - win)] + c[2u * (i - win) + 1u];
        if (sum > best)
            best = sum;
    }
    return lufs(win ? best / win : sum / n);
}
static double heard(void)                               /* what play() left in out */
{
    double l;
    weigh(0);
    l = (loud(17640) + loud(4410)) * 0.4;
    weigh(1);
    return l + (loud(17640) + loud(4410)) * 0.05 + loud(0) * 0.1;
}
static double sound(uint32_t e, uint32_t k)             /* notes and chords, three octaves */
{
    static const double W[3] = {.25, .5, .25};
    double l = 0;
    int o, q;
    for (o = -1; o < 2; o++)
        for (q = 0; q < 2; q++) {
            fresh();
            host_preset(&trk[0], e, k);
            notes(&trk[0], o, q ? 3 : 1);
            play(1024);
            l += W[o + 1] / 2 * (heard() + (q ? 0 : 3.5));
        }
    return l;
}
int main(void)
{
    uint32_t e, k, n = 0, list[256][2], i, q;
    double lo = 0, hi = -99, sum = 0, worst = 0, ref, held = 0;
    int c, stray = 0;
    out = malloc(LEN * 2u * sizeof *out);
    ref = sound(ENGI_GURDY, 0);
    for (e = 0; e < NENGINES; e++) {
        if (!eng_ok(e))
            continue;
        if (TRIMS[e].n != ENGINES[e]->npresets) {
            printf("  %s: %u sounds, %u trims\n", ENGINES[e]->name, ENGINES[e]->npresets, TRIMS[e].n);
            stray++;
        }
        for (k = 0; k < ENGINES[e]->npresets; k++) {
            double l;
            if (hidden(e, k))
                continue;
            list[n][0] = e;
            list[n++][1] = k;
            l = sound(e, k) - ref;
            if (l < lo) lo = l;
            if (l > hi) hi = l;
            if (fabs(l) > 1.5) {
                printf("  %s %s: %.1f\n", ENGINES[e]->name, ENGINES[e]->presets[k].name, l);
                stray++;
            }
        }
    }
    printf("  %u sounds, %.1f .. %.1f dB from HURDY GURDY at 0 dB\n", n, lo, hi);
    check("every sound at 0 dB as loud as the others", !stray);
    for (c = 0; c < 2; c++) {                           /* MASTER at half its knob, then full */
        srand(7);
        for (q = 0, sum = worst = 0; q < 40u; q++) {
            fresh();
            for (i = 0; i < 4u; i++) {
                uint32_t *s = list[(uint32_t)rand() % n];
                host_preset(&trk[i], s[0], s[1]);
                notes(&trk[i], i == 1u ? -1 : i == 3u ? 1 : 0, i == 0u || i == 2u ? 3u : 1u);
            }
            play(c ? 4088 : 1020);
            held += c ? 20 * log10(lim_top / (double)LIM_T) / 40 : 0;
            sum += pull / 40;
            if (pull > worst) worst = pull;
        }
        printf("  four at once, MASTER %s: over 3 dB taken off %.0f %% of the time, at most %.0f %%\n", c ? "full" : "half", sum, worst);
        if (c) printf("  held back at the most: %.1f dB on average\n", held);
        check(c ? "  full: it holds back no more than 4.4.1 did (12.9 dB at the most, on average)" : "four voices at 0 dB, MASTER at half: the limiter seldom at work",
              c ? held < 12.9 : sum < 2 && worst < 10);
    }
    check("the mixer: 0 dB where a voice starts, OFF at 0", TP[P_LEVEL].def == LEVEL_0DB && LEVEL_DB_X10[LEVEL_0DB] == 0 &&
          LEVEL_DB_X10[80] == -120 && level_gain(0, 0) == 0 && level_gain(0, LEVEL_0DB) == LEVEL_Q12[LEVEL_0DB]);
    for (e = 0, i = 1, c = 1; e < NENGINES; e++)
        for (k = 0; eng_ok(e) && k < ENGINES[e]->npresets; k++) {
            int16_t p[8];
            uint32_t j, f;
            int32_t g = 0;
            for (j = 0; j < 8u; j++)
                p[j] = ENGINES[e]->presets[k].e[j];
            f = preset_near(e, p);
            i &= !memcmp(ENGINES[e]->presets[f].e, ENGINES[e]->presets[k].e, sizeof ENGINES[e]->presets[k].e);
            for (j = 0; j < 128u; j++) {                /* the knob never goes backwards, never past what fits */
                int32_t h = level_gain(trim_of(e, k, p[0]), (int32_t)j);
                c &= h >= g && h <= LEVEL_GAIN_MAX;
                g = h;
            }
        }
    for (k = 0, q = 1; k < ENGINES[ENGI_SAMPLE]->npresets; k++) {   /* HOME's KNOB 1 turned to that instrument, from the first */
        int32_t e0 = ENGINES[ENGI_SAMPLE]->presets[k].e[0], o1[2 * CTL];
        fresh();
        host_preset(&trk[0], ENGI_SAMPLE, 0);
        trk[0].p[P_E0] = (int16_t)e0;
        for (i = 0; i < 20u; i++)
            mix_block(o1, CTL);
        for (i = 0; i < k && ENGINES[ENGI_SAMPLE]->presets[i].e[0] != e0; i++)
            ;
        q &= trk[0].trim == TRIMS[ENGI_SAMPLE].t[i];
    }
    check("SAMPLE's SET turned by hand: that instrument's level", (int)q);
    for (k = 0, q = 1; k < 2u; k++) {                   /* the first SAMPLE sound to the one furthest from its level: silent, then ringing */
        const engine_t *en = ENGINES[ENGI_SAMPLE];
        uint32_t to = 0, m;
        int32_t o1[2 * CTL], was, step;
        for (m = 0; m < en->npresets; m++)
            if (trim_of(ENGI_SAMPLE, m, en->presets[m].e[0]) < trim_of(ENGI_SAMPLE, to, en->presets[to].e[0]))
                to = m;
        fresh();
        host_preset(&trk[0], ENGI_SAMPLE, 0);
        mix_block(o1, CTL);
        if (k)
            trk_note_on(&trk[0], 60, 100);
        mix_block(o1, CTL);
        was = trk[0].trim;
        trk[0].preset = (uint8_t)to;
        trk[0].p[P_E0] = en->presets[to].e[0];
        mix_block(o1, CTL);
        step = abs(trk[0].trim - was);
        q &= k ? step == 4 : trk[0].trim == TRIMS[ENGI_SAMPLE].t[to] && step > 4;
    }
    check("another sound of the engine: its level at once in silence, eased in under a ringing note", (int)q);
    check("a sound's own values find its preset", (int)i);
    check("LEVEL rises all the way for every sound", c);
    puts(bad ? "LEVELS TEST FAILED" : "levels test passed");
    return bad != 0;
}
