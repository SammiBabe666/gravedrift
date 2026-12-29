/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.4.2: the even levels (src/levels.c). Every factory sound one can pick, at 0 dB: as loud as the others (the
 * loudest 0.4 s and 0.1 s of notes and chords over three octaves, K-weighted; half of it that, half as the ear adds it up), 2 dB over HURDY GURDY at the most, the deepest up to 4 under; four at once at 0 dB with MASTER full: the limiter seldom at work. And the mixer's numbers, OFF, and the preset nearest to a sound. */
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
static double loud(uint32_t win)                        /* LUFS of the loudest win samples (K-weighting at 44.1 kHz) */
{
    double best = 0, sum = 0;
    uint32_t i, k, n = LEN / CTL * CTL;
    for (k = 0; k < 2u; k++) {
        double a1 = 0, a2 = 0, b1 = 0, b2 = 0;
        for (i = 0; i < n; i++) {
            double x = out[2u * i + k], y = 1.53090959 * x + a1, z;
            a1 = -2.65116903 * x + 1.66363794 * y + a2;
            a2 = 1.16916686 * x - 0.71238064 * y;
            z = y + b1;
            b1 = -2 * y + 1.98916967 * z + b2;
            b2 = y - 0.98919159 * z;
            c[2u * i + k] = z * z;
        }
    }
    for (i = 0; i < n; i++) {
        sum += c[2u * i] + c[2u * i + 1u];
        if (i >= win)
            sum -= c[2u * (i - win)] + c[2u * (i - win) + 1u];
        if (sum > best)
            best = sum;
    }
    return -0.691 + 10 * log10(best / win + 1e-12);
}
/* the ear: 48 half-bark bands, each masked by its neighbours, heard above its threshold, the loudness of each added up */
#define FN 4096
#define NB 48
#define NF 160
static double fre[FN], fim[FN], thr[NB], ear[NB], spr[NB][NB];
static int band[FN / 2 + 1];
static void fft(void)
{
    uint32_t i, j, len, k;
    for (i = 1, j = 0; i < FN; i++) {
        uint32_t bit = FN >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            double t = fre[i]; fre[i] = fre[j]; fre[j] = t;
            t = fim[i]; fim[i] = fim[j]; fim[j] = t;
        }
    }
    for (len = 2; len <= FN; len <<= 1)
        for (k = 0; k < len / 2; k++) {
            double wr = cos(2 * M_PI * k / len), wi = -sin(2 * M_PI * k / len);
            for (i = k; i < FN; i += len) {
                double *ar = &fre[i], *ai = &fim[i], *br = &fre[i + len / 2], *bi = &fim[i + len / 2];
                double r = *br * wr - *bi * wi, m = *br * wi + *bi * wr;
                *br = *ar - r; *bi = *ai - m; *ar += r; *ai += m;
            }
        }
}
static double bark(double f) { return 13 * atan(.00076 * f) + 3.5 * atan(f / 7500 * f / 7500); }
static void ear_init(void)
{
    int i, j;
    for (i = 0; i <= FN / 2; i++) {
        band[i] = (int)(bark((double)i * FS / FN) / .5);
        if (band[i] >= NB) band[i] = NB - 1;
    }
    for (i = 0; i < NB; i++) {
        double z = .25 + .5 * i, f = 20;
        while (bark(f) < z && f < 20000) f += 1;
        ear[i] = 6.5 * exp(-.6 * pow(f / 1000 - 3.3, 2)) - 1e-3 * pow(f / 1000, 4);
        thr[i] = 3.64 * pow(f / 1000, -.8) - 6.5 * exp(-.6 * pow(f / 1000 - 3.3, 2)) + 1e-3 * pow(f / 1000, 4);
        thr[i] = pow(10, (thr[i] > 60 ? 60 : thr[i]) / 10);
        for (j = 0; j < NB; j++)
            spr[i][j] = pow(10, (i < j ? 27 : -12) * .5 * (i - j) / 10);
    }
}
typedef struct { double e[6][NF][NB], lufs; int n; } heard_t;     /* what a sound's six takes do in each band */
static void hear(heard_t *h, int take)
{
    uint32_t t, i, k;
    h->n = 0;
    for (t = 0; t + FN <= LEN / CTL * CTL && h->n < NF; t += FN / 2) {
        double p[NB] = {0};
        for (k = 0; k < 2u; k++) {
            for (i = 0; i < FN; i++) {
                fre[i] = out[2u * (t + i) + k] * (.5 - .5 * cos(2 * M_PI * i / FN)) * 2 / FN;
                fim[i] = 0;
            }
            fft();
            for (i = 0; i <= FN / 2; i++)
                p[band[i]] += (fre[i] * fre[i] + fim[i] * fim[i]) / 2;
        }
        for (i = 0; i < NB; i++) {
            double e = 0;
            for (k = 0; k < NB; k++)
                e += spr[i][k] * p[k] * pow(10, ear[k] / 10);
            h->e[take][h->n][i] = e;
        }
        h->n++;
    }
}
static int cmp(const void *a, const void *b) { double d = *(const double *)a - *(const double *)b; return d < 0 ? -1 : d > 0; }
static const double W[3] = {.25, .5, .25};
static double sones(const heard_t *h, double db)        /* log2, full scale at 80 + db dB SPL */
{
    double s = 0, g = pow(10, (80 + db) / 10), v[NF];
    int q, t, i;
    for (q = 0; q < 6; q++) {
        for (t = 0; t < h->n; t++)
            for (i = 0, v[t] = 0; i < NB; i++) {
                double x = .04 * pow(thr[i], .23) * (pow(.5 + .5 * h->e[q][t][i] * g / thr[i], .23) - 1);
                v[t] += x > 0 ? x : 0;
            }
        qsort(v, (size_t)h->n, sizeof *v, cmp);
        s += W[q / 2] / 2 * log2(v[h->n * 9 / 10] + 1e-3);
    }
    return s;
}
static void sound(heard_t *h, uint32_t e, uint32_t k)   /* notes and chords, three octaves */
{
    int o, q;
    h->lufs = 0;
    for (o = -1; o < 2; o++)
        for (q = 0; q < 2; q++) {
            fresh();
            host_preset(&trk[0], e, k);
            notes(&trk[0], o, q ? 3 : 1);
            play(1024);
            h->lufs += W[o + 1] / 2 * ((loud(17640) + loud(4410)) / 2 + (q ? 0 : 3.5));
            hear(h, 2 * (o + 1) + q);
        }
}
static double above(const heard_t *h, const heard_t *ref)   /* how much louder than ref, dB */
{
    double lo = -25, hi = 25, want = sones(ref, 0);
    int i;
    for (i = 0; i < 9; i++) {
        double m = (lo + hi) / 2;
        if (sones(h, m) < want) lo = m; else hi = m;
    }
    return .38 * (h->lufs - ref->lufs) - .62 * lo;
}
int main(void)
{
    uint32_t e, k, n = 0, list[256][2], i, q;
    double lo = 0, hi = -99, sum = 0, worst = 0, held = 0;
    static heard_t ref, now;
    int c, stray = 0;
    out = malloc(LEN * 2u * sizeof *out);
    ear_init();
    sound(&ref, ENGI_GURDY, 0);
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
            sound(&now, e, k);
            l = above(&now, &ref);
            if (l < lo) lo = l;
            if (l > hi) hi = l;
            if (l > 2 || l < -4) {                      /* (under: the deepest, held so they do not boom) */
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
        check(c ? "  full: it holds back under 16 dB at the most, on average (4.4.1: 12.9, but its quiet sounds went unheard)" : "four voices at 0 dB, MASTER at half: the limiter at work no more than in 4.4.1 (4 % of the time)",
              c ? held < 16 : sum < 4.5 && worst < 57);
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
            if (abs(trim_of(ENGI_SAMPLE, m, en->presets[m].e[0]) - TRIMS[ENGI_SAMPLE].t[0]) >
                abs(trim_of(ENGI_SAMPLE, to, en->presets[to].e[0]) - TRIMS[ENGI_SAMPLE].t[0]))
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
