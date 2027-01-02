/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 GHOULBOX (on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GURDY (GHOULBOX): a hurdy-gurdy. One wheel bows every string at once: it plays one melody note (MONO, LEGATO,
 * UNISON), or up to four on VOICE POLY (GRAVEDRIFT 4.5.3: a key held sounds on under the next), and its one set of
 * drones sounds under every note, whatever key is played (gurdy_block: which voice has them):
 *   the chanterelle  the melody: a band-limited saw (a bowed string's Helmholtz motion), darker with less
 *                    wheel pressure (WHL), with the rosin's friction noise
 *   the bourdon      a drone on DRN (C2 .. B2), DLVL loud
 *   the mouche       a drone a fifth above it, 5TH loud
 *   the trompette    the bourdon an octave up on the buzzing bridge: its "dog" rattles on the soundboard.
 *                    BUZZ: how hard; COUP: the wrist's strokes that kick it, in time (HOLD: always, or
 *                    1/4 1/8 1/8T 1/16 of the song tempo from the note-on: each stroke a burst that fades)
 *   the crank        COUP CRANK (GHOULBOX): SELECT is the wheel's crank (ui_input.c). Its speed is the bow's
 *                    pressure: the strings' level, brightness and rosin; stopped, they fall silent with the key
 *                    held. A sharp speed-up is a wrist stroke: the trompette's burst. WHL is then GEAR, the
 *                    speed of full pressure
 *   the body         two wooden resonances (~270 Hz box, ~1.1 kHz nose), BODY of them against the dry strings
 *   COUP DARK (GRAVEDRIFT 4.5.4, DARK GURDY): no trompette. The melody is a pair of strings a few cents apart and another
 *                    pair an octave under it (LOW: BUZZ's place); the drones are the bourdon, pairs one and two octaves
 *                    above it (OCT: 5TH's place) and no fifth, darker with WHL. The pairs beat slowly: WOBL, how far apart
 * WOBL: the wheel's unevenness, a slow random wander of pitch and loudness.
 * RING (GHOULBOX 2.3, the track's P_RING, its own page): the wheel goes on turning between the notes. While the
 * transport runs, a note's end leaves the voice at its sustain (voice.c voice_release): the melody string and the
 * trompette fade over the release (v->ring), the drones sound on until the next note, the stop, or RING OFF.
 * State: s[0..1] the box's SVF, s[2..3] the nose's, s[4] noise, s[5] the wander, s[6] samples since the
 * note-on (the strokes; COUP CRANK: the pressure, the stroke's envelope and the strokes it has seen), s[7] the
 * pressure low-pass. ph[0] chanterelle, ph[1] bourdon (x2: the trompette),
 * ph[2] mouche. */
static const char *const N_GURDY_DRN[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const N_GURDY_COUP[] = {"HOLD", "1/4", "1/8", "1/8T", "1/16", "CRANK", "DARK"};   /* (append-only) */
static const uint8_t GURDY_COUP_DIV[5] = {0, 0, 1, 4, 2};   /* N_DIV indices (fx.c div_samples) */
#define GURDY_DARK 6u                                   /* COUP DARK (GRAVEDRIFT 4.5.4) */
#define GURDY_CRANK 5u                                  /* COUP CRANK (GHOULBOX) */
static uint32_t div_samples(uint32_t div);              /* fx.c */

/* The crank (GHOULBOX: COUP CRANK). ui_input.c hands it SELECT's clicks with the input scan's frame of the last one
 * (hal/fm1_input.h enc_dfr, ~909 frames/s): speed = clicks over the time since the click before; with none, it can
 * be no more than one click over the time since the last, and nothing after CRANK_STOP. A wrist stroke: a speed
 * 1.7 x the recent one (smoothed, ~140 ms) on a wheel already turning, at most one per CRANK_GAP. One crank: every
 * CRANK track's wheel follows it (gurdy_render). Written by the UI, read by the audio: word-sized values */
#define CRANK_FPS 909u                                  /* input frames per second (10 kHz / 11 columns) */
#define CRANK_STOP (CRANK_FPS * 3u / 10u)               /* 300 ms without a click: stopped */
#define CRANK_GAP (CRANK_FPS * 7u / 100u)               /* 70 ms between strokes */
#define CRANK_TURNING (6u * 16u)                        /* strokes only on a wheel turning at 6 clicks/s or more */
static volatile struct {
    uint32_t speed;                                     /* clicks per second x 16, 0 = stopped */
    uint8_t strokes;                                    /* wrist strokes so far (wraps): a change is a new one */
} crank;
static struct { uint32_t last, avg, stroke; } crank_m;  /* the last click's frame, the recent speed, the last stroke's */

static void crank_clicks(uint32_t n, uint32_t fr)      /* n clicks (either way), the last at frame fr */
{
    uint32_t dt = fr - crank_m.last, v = dt > CRANK_STOP ? 0u : n * CRANK_FPS * 16u / (dt ? dt : 1u);
    crank_m.last = fr;                                  /* (from a stop: no speed yet, the next click has one) */
    if (!crank_m.avg) {                                 /* turning again: the recent speed is this one (no stroke) */
        crank_m.avg = v;
    } else {
        if (v * 10u > crank_m.avg * 17u && crank_m.avg >= CRANK_TURNING && fr - crank_m.stroke >= CRANK_GAP) {
            crank.strokes++;
            crank_m.stroke = fr;
        }
        crank_m.avg = v ? (uint32_t)((int32_t)crank_m.avg + ((int32_t)v - (int32_t)crank_m.avg) * (int32_t)(dt < 128u ? dt : 128u) / 128) : 0u;
    }
    crank.speed = v;
}

static void crank_idle(uint32_t now)                   /* no click since the last: slowing, then stopped */
{
    uint32_t e = now - crank_m.last;
    if (e > CRANK_STOP) {
        crank.speed = 0;
        crank_m.avg = 0;
    } else if (e && crank.speed > CRANK_FPS * 16u / e) {
        crank.speed = CRANK_FPS * 16u / e;
    }
}

/* a track that cranks: GURDY at COUP CRANK (ui_input.c: SELECT is the crank while there is one) */
static int crank_track(const track_t *t)
{
    return t->eng_req % NENGINES == ENGI_GURDY && t->p[P_E5] == (int16_t)GURDY_CRANK;
}

/* RING: the drones ring through the rests: a GURDY track with RING ON while the transport runs (voice.c voice_release),
 * not muted (a muted track plays no next note: its drones would ring on, and GLO's mute would not silence them) */
static int gurdy_rings(const track_t *t)
{
    return t->p[P_RING] && !t->p[P_MUTE] && t->engine == ENGI_GURDY && song.playing;
}

/* the presets that ring (bit k: GURDY_PRESETS[k]; ui.c sound loads): HURDY GURDY, DRONE WHEEL, BAGPIPE, DARK GURDY */
#define GURDY_RING 0x63u

/* the bow's pressure (Q15) for the crank's speed: GEAR (WHL) is the speed of full pressure, 60 clicks/s (0) .. 12
 * (127); below 2 clicks/s none; linear between (a slow crank ~6 dB under a full one at half its speed) */
static int32_t crank_pressure(int32_t gear)
{
    int32_t full = (60 - gear * 48 / 127) * 16 - 32, x = (int32_t)crank.speed - 32;
    if (x <= 0)
        return 0;
    return x >= full ? 32767 : x * 32767 / full;
}

/* GRAVEDRIFT 4.5.3: POLY: every voice has a melody string, one of them (own) the drones and the trompette too. They stay
 * with it until another is louder (it was let go, or given up), then pass on in one block: old fades out, own in, the
 * same phases and strokes, so nothing doubles and nothing stops. One voice: always its own */
#define GURDY_NONE 255u
static struct { uint8_t own, old, in; } gw[NPART];      /* in: own fades in over this block */
/* COUP DARK: the strings a voice has no phase for. mel: the melody's second, the octave under it, that one's second; the
 * drones' are the part's (one set): the octave, its second, the bourdon's second, their low-pass; nx: after this block */
typedef struct { uint32_t ph[3]; int32_t lp; } gdark_t;
static struct { uint32_t mel[4][3]; gdark_t d, nx; } gd[NPART];
static void gurdy_block(track_t *t)
{
    uint32_t i, ti = (uint32_t)(t - trk), own = gw[ti].own, best = GURDY_NONE;
    gw[ti].old = GURDY_NONE;
    gw[ti].in = 0;
    gd[ti].d = gd[ti].nx;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].stage != 4u && (best == GURDY_NONE || t->v[i].env_out > t->v[best].env_out))
            best = i;
    if (best == GURDY_NONE || best == own)
        return;
    if (own < NVOICE) {
        const voice_t *o = &t->v[own];
        voice_t *b = &t->v[best];
        if (o->active && o->stage != 4u && b->env_out <= o->env_out + 300)
            return;                                     /* (about 1 %: two held keys do not pass them to and fro) */
        if (b->env_out) {                               /* (a first note: its own phases and strokes, from silence) */
            b->ph[1] = o->ph[1];
            b->ph[2] = o->ph[2];
            if (t->p[P_E5] != (int16_t)GURDY_CRANK)
                b->s[6] = o->s[6];
            gw[ti].in = 1;
        }
        if (o->active)
            gw[ti].old = (uint8_t)own;
    }
    gw[ti].own = (uint8_t)best;
}

static void gurdy_note_on(track_t *t, voice_t *v)
{
    v->s[6] = 0;                                        /* the strokes start with the note */
    if (!v->env_out || v->ring == 255u)                 /* RING: the melody string plays; on drones still */
        v->ring = 255;                                  /* sounding it comes back over the attack (no click) */
    if (t->p[P_E5] == (int16_t)GURDY_CRANK)             /* the crank: the wheel's pressure now (already turning: */
        v->s[6] = crank_pressure(t->p[P_E3]) | (int32_t)((uint32_t)crank.strokes << 24);   /* at once), no burst */
    if (!v->s[4])
        v->s[4] = 0x5EED1234 + (int32_t)v->age;
}

/* the SVF's band-pass (tsvf_lp's v1): the same state update, the other output */
static inline int32_t gurdy_bp(const tsvf_t *c, int32_t in, int32_t *ic1, int32_t *ic2)
{
    int32_t v3 = in - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    return v1;
}

static void gurdy_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t drn = 36 + clamp(p[P_E0], 0, 11), dlvl = p[P_E1] * 200, flvl = p[P_E2] * 170, whl = p[P_E3];
    int32_t buzz = p[P_E4] * 258, body = p[P_E6] * 258, wobl = p[P_E7];
    uint32_t coup = (uint32_t)clamp(p[P_E5], 0, 6), i;
    int32_t dd, fd, df = temper(p, (uint32_t)drn, &dd) - v->tfine, ff = temper(p, (uint32_t)drn + 7u, &fd) - v->tfine;
    uint32_t inc = m->inc, dinc = cents_inc(drn * 16 + dd, 0, m->fine + df), finc = cents_inc((drn + 7) * 16 + fd, 0, m->fine + ff);
                                                        /* GHOULBOX: the drones on TEMP's own degrees, not the note's */
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2];
    int32_t b1 = v->s[0], b2 = v->s[1], n1 = v->s[2], n2 = v->s[3], nst = v->s[4], wob = v->s[5], cnt = v->s[6];
    int32_t lp = v->s[7], kp = 6000 + whl * 200, fric = whl * 24, e0, e1, de, e, w, pr = 32767, dpr = 0, g = 32767, dg = 0;
    int rg;
    uint32_t ti = (uint32_t)(t - trk), vi = (uint32_t)(v - t->v), mine = vi == gw[ti].own, dr = mine || vi == gw[ti].old;
    int32_t dw = mine ? 0 : 32767, ddw = (mine ? 32767 : -32767) / (int32_t)n;   /* the drones passing (gurdy_block) */
    int ramp = mine ? gw[ti].in : dr, dark = coup == GURDY_DARK;
    gdark_t gs = gd[ti].d;
    uint32_t *mel = gd[ti].mel[vi & 3u], minc = 0, sinc = 0, oinc = 0, binc = 0;
    tsvf_t box, nose;
    /* the wheel's wander: a leaky random walk, once per block; pitch +-~12 ct and loudness +-~8 % at WOBL 127 */
    wob += (int32_t)(noise32(&nst) >> 22) - 512;
    wob -= wob >> 6;
    w = (wob * wobl) >> 10;                             /* +-~32000 at the extremes */
    inc += (uint32_t)((int32_t)(inc >> 12) * (w >> 10));
    /* the trompette's strokes: its envelope at this block's start and end, linear between */
    if (coup == GURDY_CRANK) {                          /* the crank: the pressure (to the speed's, ~15 ms up, ~60 ms
                                                         * down), the strokes' envelope (a burst fading over ~90 ms) */
        uint32_t st = (uint32_t)cnt, ev = (st >> 15) & 0x1FFu, seen = st >> 24, fall = n * 511u / (FS * 90u / 1000u);
        int32_t pa = (int32_t)(st & 0x7FFFu), pb = crank_pressure(whl);
        int32_t d = ((pb - pa) * (int32_t)(n * 32768u / (FS * (pb > pa ? 15u : 60u) / 1000u))) >> 15;
        pb = d ? pa + d : pb;                           /* (the last step below -50 dB: at once) */
        if (seen != crank.strokes) {
            seen = crank.strokes;
            ev = 511u;
        }
        e0 = buzz ? (int32_t)ev << 6 : 0;
        ev -= ev < fall ? ev : fall;
        e1 = buzz ? (int32_t)ev << 6 : 0;
        cnt = (int32_t)((uint32_t)pb | ev << 15 | seen << 24);
        whl = (pa * 127) >> 15;                         /* the pressure is the wheel's: the tone and the rosin */
        kp = 6000 + whl * 200;
        fric = whl * 24;
        pr = pa;
        dpr = (pb - pa) / (int32_t)n;
    } else if (!buzz || dark)
        e0 = e1 = 0;
    else if (!coup)
        e0 = e1 = 32767;
    else {
        uint32_t per = div_samples(GURDY_COUP_DIV[coup]), a = (uint32_t)cnt % per, fall = per * 2u / 5u + 1u;
        uint32_t kf = (32767u << 8) / fall;             /* each stroke falls over 2/5 of its division */
        e0 = a < fall ? 32767 - (int32_t)((a * kf) >> 8) : 0;
        a += n;
        e1 = a < fall ? 32767 - (int32_t)((a * kf) >> 8) : a >= per ? 32767 : 0;
    }
    if (!v->gate && v->stage < 3u && (!gurdy_rings(t) || !mine))
        v->stage = 3;                                   /* RING off, or the transport stopped: the drones' release (or
                                                         * another voice has them) */
    rg = v->ring < 255u || (!v->gate && v->stage < 3u);
    if (rg) {                                           /* RING: the melody string and the trompette fade over the */
        uint32_t r = v->ring, k = (r * ENV_EXP[p[P_REL] & 127]) >> 16;   /* release's curve (Q8: a step a block at */
        int32_t g1;                                     /* least, so ~0.2 s at most), back over the attack's */
        if (!v->gate)
            v->ring = (uint8_t)(r > (k ? k : 1u) ? r - (k ? k : 1u) : 0u);
        else if ((k = ENV_LIN[p[P_ATK] & 127] >> 16) < 255u - r)
            v->ring = (uint8_t)(r + (k ? k : 1u));
        else
            v->ring = 255;
        g = (int32_t)(r << 7 | r >> 1);                 /* (Q15: 255 is 32767) */
        g1 = (int32_t)((uint32_t)v->ring << 7 | (uint32_t)v->ring >> 1);
        dg = (g1 - g) / (int32_t)n;
        e0 = mulq15(e0, g);
        e1 = mulq15(e1, g1);
    }
    if (dark) {                                         /* the pairs: WOBL 55 is 4 cents, a third of it in the low ones */
        uint32_t k = (uint32_t)clamp(wobl, 0, 127) * 11u;
        minc = inc + (((inc >> 14) * k) >> 4);
        sinc = (inc >> 1) + (((inc >> 14) * k) >> 5) / 3u;
        oinc = (dinc << 1) + (((dinc >> 13) * k) >> 4);
        binc = dinc + (((dinc >> 14) * k) >> 4) * 2u / 5u;
    }
    de = (e1 - e0) / (int32_t)n;
    e = e0;
    tsvf_coef(&box, 44 << 8, 70);                      /* ~270 Hz (CUTOFF_HZ: 30 Hz .. 16 kHz over 0..127) */
    tsvf_coef(&nose, 73 << 8, 90);                     /* ~1.1 kHz */
    for (i = 0; i < n; i++) {
        int32_t s, x, r, tr, nz = (int32_t)(noise32(&nst) >> 17) - 16384;
        s = osc_saw(ph0, inc);                          /* the chanterelle, through the pressure low-pass */
        if (dark) {
            s = ((s + osc_saw(mel[0], minc)) * 5 >> 4) + mulq15((osc_saw(mel[1], inc >> 1) + osc_saw(mel[2], sinc)) >> 1, buzz);
            mel[0] += minc;
            mel[1] += inc >> 1;
            mel[2] += sinc;
            lp += mulq15((s - lp) >> 2, kp) * 4;         /* (|s| < 54000) */
        } else
            lp += mulq15(s - lp, kp);
        x = lp + mulq15(nz, fric);                      /* .. and the rosin */
        if (rg) {                                       /* RING: fading after its note */
            x = mulq15(x, g);
            g += dg;
        }
        if (dark) {
            if (dr) {
                int32_t d = mulq15((osc_saw(ph1, dinc) * 11 + osc_saw(gs.ph[2], binc) * 5) >> 4, dlvl)
                          + mulq15((osc_saw(gs.ph[0], dinc << 1) * 10 + osc_saw(gs.ph[1], oinc) * 6) >> 4, flvl)
                          + mulq15((osc_saw(gs.ph[0] << 1, dinc << 2) + osc_saw(gs.ph[1] << 1, oinc << 1)) >> 1, flvl >> 1);
                gs.ph[0] += dinc << 1;
                gs.ph[1] += oinc;
                gs.ph[2] += binc;
                gs.lp += mulq15((d - gs.lp) >> 2, kp + 2500) * 4;   /* (|d| < 58000: 2 bits spare) */
                x += ramp ? mulq15(gs.lp >> 2, dw) * 4 : gs.lp;
                dw += ddw;
            }
        } else if (ramp) {                              /* the drones pass to this voice, or from it */
            int32_t d = mulq15(osc_saw(ph1, dinc), dlvl) + mulq15(osc_saw(ph2, finc), flvl);
            if (e > 0) {
                tr = osc_saw(ph1 << 1, dinc << 1);
                tr = clamp(tr * 3, -24000, 24000) + ((ph1 << 1) < 0x30000000u ? nz * 2 : 0);
                d += mulq15(mulq15(tr, e), buzz);
            }
            x += mulq15(d >> 2, dw) * 4;
            dw += ddw;
        } else if (dr)
            x += mulq15(osc_saw(ph1, dinc), dlvl) + mulq15(osc_saw(ph2, finc), flvl);   /* the drones */
        if (dr && !ramp && e > 0) {                                    /* the trompette: the dog chatters at each period's start */
            tr = osc_saw(ph1 << 1, dinc << 1);
            tr = clamp(tr * 3, -24000, 24000) + ((ph1 << 1) < 0x30000000u ? nz * 2 : 0);   /* 1.3: the chatter x2 */
            x += mulq15(mulq15(tr, e), buzz);           /* (|tr| < 56768: no overflow at BUZZ 127) */
        }
        e += de;
        ph0 += inc;
        ph1 += dinc;
        ph2 += finc;
        x >>= 1;                                        /* (four sources: the filters' range) */
        r = gurdy_bp(&box, x, &b1, &b2) + (gurdy_bp(&nose, x, &n1, &n2) >> 1);
        x += mulq15(r - x, body);
        x = soft_knee(x, 20000);
        if (coup == GURDY_CRANK) {                      /* the crank's pressure: the strings the wheel bows, and the */
            x = mulq15(x, pr);                          /* body with them (still: silent, the body's ring too) */
            pr += dpr;
        }
        out[i] += voice_amp(x, m, i) << 1;
    }
    (void)cnt;
    if (mine)
        gd[ti].nx = gs;
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->ph[2] = ph2;
    v->s[0] = b1;
    v->s[1] = b2;
    v->s[2] = n1;
    v->s[3] = n2;
    v->s[4] = nst;
    v->s[5] = wob;
    v->s[6] = coup == GURDY_CRANK ? cnt : cnt + (int32_t)n;
    v->s[7] = lp;
}

static const preset_t GURDY_PRESETS[] = {
    /* name, {DRN, DLVL, 5TH, WHL, BUZZ, COUP, BODY, WOBL}, {A D S R}, fenv, mono */
    /* GHOULBOX presets (tools/ghoulbox_presets.py) */
    {"HURDY GURDY", {2, 90, 50, 80, 85, 2, 70, 40}, {8, 64, 127, 40}, 0, 1, FX(5, 10, 0, 90), PAT(15)},
    {"DRONE WHEEL", {2, 127, 110, 45, 0, 0, 105, 70}, {50, 64, 127, 100}, 0, 1, FX(0, 20, 0, 110), PAT(17)},
    {"DANCE GURDY", {2, 45, 0, 120, 127, 4, 35, 20}, {2, 64, 127, 25}, 0, 1, FX(12, 0, 0, 70), PAT(21)},
    {"TROMPETTE", {2, 60, 0, 95, 110, 0, 60, 30}, {4, 64, 127, 40}, 0, 1, FX(15, 0, 0, 85), PAT(18)},
    {"VIELLE", {2, 0, 0, 70, 0, 0, 100, 45}, {35, 64, 120, 70}, 0, 1, FX(0, 25, 10, 100), PAT(19)},
    {"BAGPIPE", {2, 127, 90, 127, 0, 0, 25, 0}, {4, 64, 127, 30}, 0, 1, FX(18, 0, 0, 80), PAT(15)},
    /* GHOULBOX end */
    {"DARK GURDY", {2, 127, 118, 62, 89, 6, 80, 55}, {22, 64, 127, 70}, 0, 0, FX(5, 10, 0, 116), PAT(15)},   /* GRAVEDRIFT 4.5.4 */
};

/* COUP CRANK: WHL is GEAR (crank_pressure) */
static const param_desc_t GURDY_D_GEAR = {"GEAR", F_PCT, 0, 127, 80, 0, 0};
static const param_desc_t GURDY_D_LOW = {"LOW", F_PCT, 0, 127, 89, 0, 0}, GURDY_D_OCT = {"OCT", F_PCT, 0, 127, 118, 0, 0};   /* COUP DARK */
static const param_desc_t *gurdy_desc(const track_t *t, uint32_t k)
{
    if (t->p[P_E5] == (int16_t)GURDY_DARK)
        return k == 4u ? &GURDY_D_LOW : k == 2u ? &GURDY_D_OCT : 0;
    return k == 3u && t->p[P_E5] == (int16_t)GURDY_CRANK ? &GURDY_D_GEAR : 0;
}

static const engine_t ENG_GURDY = {
    .name = "GURDY",
    .page_title = {"DRONE", "WHEEL"},
    .edit = {
        {"DRN", F_ENUM, 0, 11, 2, N_GURDY_DRN, 0},
        {"DLVL", F_PCT, 0, 127, 90, 0, 0},
        {"5TH", F_PCT, 0, 127, 50, 0, 0},
        {"WHL", F_PCT, 0, 127, 80, 0, 0},
        {"BUZZ", F_PCT, 0, 127, 60, 0, 0},
        {"COUP", F_ENUM, 0, 6, 2, N_GURDY_COUP, 0},
        {"BODY", F_PCT, 0, 127, 70, 0, 0},
        {"WOBL", F_PCT, 0, 127, 40, 0, 0},
    },
    .presets = GURDY_PRESETS,
    .npresets = NELEM(GURDY_PRESETS),
    .note_on = gurdy_note_on,
    .render = gurdy_render,
    .desc = gurdy_desc,
    .knob = {P_E4, P_E3, P_E1, P_REL},
    .block = gurdy_block,
    .poly = 4,                                          /* POLY (4.5.3: was 1); UNISON stays one (voice.c trk_nunison) */
    .keep = 0xAF,                                       /* the body, the wander and the pressure carry on */
};
