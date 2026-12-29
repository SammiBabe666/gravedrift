/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.5: HOME > SEANCE (after MUTATE), what was played without recording it, as steps. seance.c remembers; here the
 * take shown is fitted to 1/16 steps, afresh from the times it was played at whenever a knob turns, into a copy (mu_buf: MUTATE
 * is another page) that can be heard and kept. Nothing here changes what is remembered.
 * White key 1 HEAR (again: silence), 2 OLDER, 3 NEWER take, 4 LOOSE (each step's NUDGE keeps the early and the late) or TIGHT.
 * KNOB 1 START, 2 LENGTH (up to 64), 3 SPEED, 4 TO, any of the 64 patterns. OCT+ keeps it; one with notes in it: asked first.
 * A take played while the sequencer was stopped is a pattern of its own: its first note is step 1, SPEED is guessed from the
 * notes, and after a keep the FM-1 can take that speed. One played while it ran lies where it was played: with the other
 * tracks as they are, at their speed. */
static struct {
    uint16_t k[SE_N];                                   /* each note's step in the take, from 0 */
    uint8_t len[SE_N];                                  /* .. its steps (255 at the most) */
    int8_t nd[SE_N];                                    /* .. how far from the step it was played, 1/16 of it */
    union { uint16_t lead[SE_N], gap[256]; } u;         /* (while it is worked out) */
    uint32_t take, w;                                   /* the take shown (its number), se.w as it was read */
    uint32_t n, first, total;                           /* its notes, the first one's number, its steps */
    uint32_t start;                                     /* KNOB 1, from 0 */
    uint8_t open, have, run, tight, touched;
    uint8_t len_s, bpm, to, mask, cur;                  /* KNOB 2, 3, 4 (+ 1; 0: the next empty one); tracks with notes; mu_buf[] */
} sv __attribute__((section(".pool")));
#define SV_G16(bpm) ((uint32_t)FS * 240u / CTL / (bpm))  /* a 1/16 in 1/16 blocks */
#define SV_CHORD (FS * 45u / 1000u / CTL)                /* fingers this close together are one chord */
#ifndef SV_PRIOR
#define SV_PRIOR 10u
#define SV_FOLLOW 2
#endif

static int seance_on(void) { return !ui.home && cur_page()->graph == GR_SEANCE; }
static int seance_keys_on(void) { return seance_on() && sv.have && !ui.menu && !ui.confirm && !ui.layer; }
static const se_ev_t *sv_ev(uint32_t i) { return &se.ev[(sv.first + i) % SE_N]; }
static uint32_t sv_len(const se_ev_t *e, uint32_t now) { return e->len != SE_HELD ? e->len : (int32_t)(now - e->at) > 0 ? now - e->at : 1u; }
/* the first take still remembered */
static uint32_t sv_oldest(void)
{
    uint32_t tw = se.tw, a = tw > SE_TAKES ? tw - SE_TAKES : 0u, w = se.w;
    while (a + 1u < tw && w - se.take[(a + 1u) % SE_TAKES].first >= SE_N)
        a++;
    return a;
}

/* the speed: that of 1/16s the gaps between the notes are whole numbers of, most nearly (a finer grid only counts as better
 * when it is, for its size); two gaps together count too. Among equals, the one nearest to the FM-1's BPM */
static uint32_t sv_guess(void)
{
    uint16_t *d = sv.u.gap;                             /* (a long take: its last 256) */
    uint32_t i, n = 0, b, best = 0, at = 0, prev = 0, last = 0, m = 0, own = (uint32_t)song.g[G_BPM];
    for (i = 0; i < sv.n; i++) {
        uint32_t t = sv_ev(i)->at - sv_ev(0)->at, g = t - last;
        if (i && g <= SV_CHORD)
            continue;
        if (i && g < 5000u) {                            /* (up to 3.6 s) */
            d[n++ & 255u] = (uint16_t)g;
            if (prev && prev + g < 5000u)
                d[n++ & 255u] = (uint16_t)(prev + g);
        }
        prev = i ? g : 0u;
        last = t;
        m++;
    }
    if (m < 3u || !n)
        return (uint32_t)clamp((int32_t)own, 40, 240);
    n = n < 256u ? n : 256u;
    for (b = 50; b <= 180u; b++) {
        uint32_t g = SV_G16(b), sum = 0, wt = 0, r;
        for (i = 0; i < n; i++) {
            uint32_t x = (uint32_t)d[i] * 16u, q = (x + g / 2u) / g, w = 64u / (4u + q);
            int32_t e = (int32_t)(x - q * g) * 64 / (int32_t)g;
            sum += w * (q ? (uint32_t)(e * e) : 4096u);
            wt += w;
        }
        sum = sum * 16u / (wt ? wt : 1u);
        r = b > own ? b * 64u / own : own * 64u / b;      /* 64 .. : how far from the FM-1's */
        sum += (r - 64u) * SV_PRIOR;
        if (!at || sum < best) {
            best = sum;
            at = b;
        }
    }
    return at;
}
static void sv_set_len(uint32_t i, uint32_t n) { sv.len[i] = (uint8_t)(n < 1u ? 1u : n > 255u ? 255u : n); }
/* each note's step, length and nudge, from the times */
static void sv_fit(void)
{
    uint16_t *lead = sv.u.lead;
    uint32_t i, j, n = 0, now, w = se.w, k = 0;
    const se_take_t *tk = &se.take[sv.take % SE_TAKES];
    sv.first = w - tk->first > SE_N ? w - SE_N : tk->first;
    sv.n = (sv.take + 1u < se.tw ? se.take[(sv.take + 1u) % SE_TAKES].first : w) - sv.first;
    sv.n = sv.n < SE_N ? sv.n : SE_N;
    sv.run = tk->run;
    now = se_now(se.run);
    sv.total = 0;
    if (!sv.n)
        return;
    if (sv.run) {                                       /* on the beat it was played to */
        uint32_t sw = (uint32_t)track_swing(&trk[se_trk(sv_ev(0))]) * 256u / 250u, off = 0;
        for (i = 0; i < sv.n; i++) {
            const se_ev_t *e = sv_ev(i);
            int32_t x = (int32_t)e->at - tk->org, r;
            x = x > 0 ? x : 0;
            r = x & 511;
            k = (uint32_t)x >> 9 << 1;
            if (r >= (int32_t)(512u + 256u + sw) / 2)
                k += 2u, r -= 512;
            else if (r >= (int32_t)(256u + sw) / 2)
                k++, r -= (int32_t)(256u + sw);
            if (!i)
                off = k / tk->loop * tk->loop;            /* (its loop: the first note's) */
            sv.k[i] = (uint16_t)(k >= off ? k - off : 0u);
            sv.nd[i] = (int8_t)((r + (r < 0 ? -8 : 8)) / 16);
            sv_set_len(i, (sv_len(e, now) + 128u) / 256u);
        }
    } else {
        int32_t g = (int32_t)SV_G16(sv.bpm ? sv.bpm : 1u), p = 0;
        uint32_t t0 = sv_ev(0)->at, at = 0;
        for (i = 0; i < sv.n; i++) {                    /* which step: from the one before, the beat drifting along */
            uint32_t t = sv_ev(i)->at - t0;
            if (!i || t - at > SV_CHORD) {
                int32_t d = (int32_t)(t * 16u) - p, q = d > 0 ? (d + g / 2) / g : 0;
                k += (uint32_t)q;
                p += q * g;
                p += ((int32_t)(t * 16u) - p) / SV_FOLLOW;
                at = t;
                lead[n++] = (uint16_t)i;
            }
            sv.k[i] = (uint16_t)(k < 65000u ? k : 65000u);
            sv_set_len(i, (sv_len(sv_ev(i), now) * 16u + (uint32_t)g / 2u) / (uint32_t)g);
        }
        for (i = 0; i < n; i++) {                       /* early or late: against the beat of the notes around it */
            uint32_t a = i > 8u ? i - 8u : 0u, b = i + 8u < n ? i + 8u : n - 1u, c = 0;
            int32_t sk = 0, st = 0, skk = 0, skt = 0, sl = g, den, r;
            uint32_t ti = sv_ev(lead[i])->at;
            for (j = a; j <= b; j++) {
                int32_t dk = (int32_t)sv.k[lead[j]] - (int32_t)sv.k[lead[i]], dt = (int32_t)(sv_ev(lead[j])->at - ti);
                if (dk < -32 || dk > 32)
                    continue;
                c++;
                sk += dk;
                st += dt;
                skk += dk * dk;
                skt += dk * dt;
            }
            den = (int32_t)c * skk - sk * sk;
            if (c > 2u && den > 0) {
                int32_t num = (int32_t)c * skt - sk * st;
                sl = num / den * 16 + num % den * 16 / den;
                if (sl < g * 3 / 4 || sl > g * 5 / 4)
                    sl = g;
            }
            r = c > 1u ? (sl / (int32_t)c * sk + sl % (int32_t)c * sk / (int32_t)c) - st * 16 / (int32_t)c : 0;   /* the note, from the line */
            r = (r * 16 + (r < 0 ? -sl : sl) / 2) / sl;
            r = r < -8 ? -8 : r > 7 ? 7 : r;
            for (j = lead[i]; j < sv.n && (i + 1u == n || j < lead[i + 1u]); j++)
                sv.nd[j] = (int8_t)r;
        }
    }
    for (i = 0; i < sv.n; i++) {
        if (sv.k[i] + (uint32_t)sv.len[i] > sv.total)
            sv.total = sv.k[i] + (uint32_t)sv.len[i];
    }
}
/* the steps of START and LENGTH into copy c */
static void sv_build(uint32_t c)
{
    uint8_t hold[NTRK][NSTEP];
    uint32_t i, j, tr, pass, L = sv.len_s;
    sv.mask = 0;
    memset(hold, 0, sizeof hold);
    for (tr = 0; tr < NTRK; tr++)
        for (i = 0; i < NSTEP; i++)
            memset(&mu_buf[c][tr][i], 0, sizeof mu_buf[c][tr][i]), mu_buf[c][tr][i].time = ST_REST;
    for (pass = 0; pass < 2u; pass++)
        for (i = 0; i < sv.n; i++) {
            const se_ev_t *e = sv_ev(i);
            uint32_t len = sv.len[i], note = e->note & 127u, vel = e->vel & 127u;
            int32_t at = (int32_t)sv.k[i] - (int32_t)sv.start;
            step_t *s;
            tr = se_trk(e);
            if (pass) {                                 /* held from before START: from step 1 on, when nothing begins there */
                if (at >= 0 || at + (int32_t)len < 2 || (mu_buf[c][tr][0].n && !(hold[tr][0] & 128u)))
                    continue;
                len = (uint32_t)(at + (int32_t)len);
                at = 0;
            } else if (at < 0 || at >= (int32_t)L)
                continue;
            s = &mu_buf[c][tr][at];
            if (!s->n || trk_vmode(&trk[tr]) != V_POLY) {
                int32_t nd = sv.nd[i];
                if (!sv.run && (at & 1))                /* (the steps' own places: SWING, CLOCK's) */
                    nd -= clamp(song.g[G_SWING], 0, SWING_MAX) * 16 / 250;
                step_set_nudge(s, sv.tight || pass ? 0 : nd);
                s->flags &= SF_NUDGE;
                s->n = s->vel = 0;
                hold[tr][at] = 0;
            }
            s->time = ST_NOTE;
            for (j = 0; j < s->n && s->note[j] != note; j++)
                ;
            if (j == s->n) {
                s->n = (uint8_t)(s->n < 4u ? s->n + 1u : 4u);
                s->note[s->n - 1u] = (uint8_t)note;
            }
            if (vel > 110u)
                s->flags |= SF_ACCENT;
            if (vel > s->vel)
                s->vel = (uint8_t)vel;
            len = len < NSTEP ? len : NSTEP;
            if (len > (hold[tr][at] & 127u))
                hold[tr][at] = (uint8_t)len;
            if (pass)
                hold[tr][at] |= 128u;
            sv.mask |= (uint8_t)(1u << tr);
        }
    for (tr = 0; tr < NTRK; tr++)
        for (i = 0; i < L; i++)
            for (j = 1; j < (hold[tr][i] & 127u) && i + j < L && !mu_buf[c][tr][i + j].n; j++)
                mu_buf[c][tr][i + j].time = ST_TIE;
}
static uint32_t sv_hear_mask(void) { return sv.run ? sv.mask : 15u; }
/* a knob or key 4 turned: fitted again; what is heard goes on with it */
static void sv_again(int fit)
{
    uint32_t c = sh.on && sh.play == sv.cur ? sv.cur ^ 1u : sv.cur, f, on = sh.on;
    if (fit)
        sv_fit();
    sv.start = sv.total && sv.start >= sv.total ? sv.total - 1u : sv.start;
    sv_build(c);
    sv.cur = (uint8_t)c;
    ui.force = 1;
    if (!on)
        return;
    f = motion_guard();
    if (sh.on) {
        sh.play = (uint8_t)c;
        sh.len = sv.len_s;
        sh.tight = sv.tight;
        if (sh.solo)
            solo_beat = sv.run ? 0u : (uint32_t)FS * 60u / sv.bpm;
        if (sh.on != sv_hear_mask())
            sh_stop();
    }
    motion_unguard(f);
}
static void sv_hush(void)
{
    uint32_t f = motion_guard();
    sh_stop();
    motion_unguard(f);
}
/* take a, as it would mostly be wanted: all of it, in whole bars; of a long one the last 64 steps */
static void sv_show(uint32_t a)
{
    uint32_t bar, t;
    sv_hush();
    sv.take = a;
    sv.w = se.w;
    sv.have = 1;
    sv.touched = 0;
    sv.bpm = (uint8_t)clamp(song.g[G_BPM], 40, 240);
    sv_fit();
    if (!sv.run) {
        sv.bpm = (uint8_t)sv_guess();
        sv_fit();
    }
    bar = sv.run ? se.take[a % SE_TAKES].loop : 16u;
    t = sv.total > 1u ? sv.total : 1u;
    if (t > bar && t % bar && t % bar <= 2u && sv.n && sv.k[sv.n - 1u] < t / bar * bar)
        t -= t % bar;                                   /* (the last note let go a little over the bar) */
    t = (t + bar - 1u) / bar * bar;
    if (t > NSTEP) {
        uint32_t l = NSTEP / bar * bar;
        sv.start = t - l;
        t = l;
    } else
        sv.start = 0;
    sv.len_s = (uint8_t)t;
    sv_again(0);
}
static void seance_forget(void)                         /* (other music: what is heard ends; what was played stays) */
{
    sv_hush();
    sv.open = 0;
}
static void seance_tick(void)
{
    uint32_t a;
    if (!seance_on()) {
        if (sv.open)
            sv_hush();
        sv.open = 0;
        return;
    }
    if (!sv.open) {
        sv.open = 1;
        sv.have = 0;
        sv.to = 0;
        if (se.tw)
            sv_show(se.tw - 1u);
    }
    if (sh.on && (chain_busy() || (song.rec && song.playing)))
        sv_hush();
    a = sv_oldest();
    if (sv.have && sv.take < a)                         /* (played over by the newest notes) */
        sv_show(a);
    else if (se.w != sv.w && !se.nopen && !sh.on && !ui.confirm && se.blk - se.endb > FS * 3u / 2u / CTL) {
        if (!sv.have || (!sv.touched && sv.take + 1u >= se.tw) || (!sv.touched && sv.w == se.take[(sv.take + 1u) % SE_TAKES].first))
            sv_show(se.tw - 1u);                        /* played meanwhile: it comes in when the hands are still */
        else
            sv.w = se.w;
        ui.force = 1;
    }
}
static void seance_hear(void)
{
    uint32_t f;
    if (sh.on) {
        sv_hush();
        return;
    }
    if (chain_busy() || (song.rec && song.playing)) {
        ui_message(chain_busy() ? "STOP THE SONG FIRST" : "STOP RECORDING FIRST");
        return;
    }
    if (!sv.run && transport_busy()) {
        ui_message("STOP TO HEAR IT");                  /* (it has a speed of its own) */
        return;
    }
    if (!sv.mask) {
        ui_message("NO NOTES IN THERE");
        return;
    }
    f = motion_guard();
    sh.play = sv.cur;
    sh.len = sv.len_s;
    sh.tight = sv.tight;
    sh.straight = !sv.run;
    if (!song.playing)
        solo_beat = sv.run ? 0u : (uint32_t)FS * 60u / sv.bpm;
    sh_start(sv_hear_mask(), !song.playing);
    motion_unguard(f);
}
static void seance_keys(uint32_t notes)
{
    uint32_t k;
    for (k = 0; k < 27u && !(notes >> k & 1u); k++)
        ;
    if (k == 27u || key_black(k) || key_place(k) > 3u || !sv.have)
        return;
    k = key_place(k);
    ui.force = 1;
    if (!k) {
        seance_hear();
    } else if (k == 3u) {
        sv.tight ^= 1u;
        sv.touched = 1;
        sv_again(0);
        ui_message(sv.tight ? "TIGHT: ON THE STEPS" : "LOOSE: AS YOU PLAYED");
    } else {
        uint32_t a = sv_oldest();
        if (k == 1u ? sv.take <= a : sv.take + 1u >= se.tw) {
            ui_message(k == 1u ? "NONE OLDER" : "NONE NEWER");
            return;
        }
        sv_show(sv.take + (k == 1u ? 0xFFFFFFFFu : 1u));
        sv.touched = 1;                                 /* (picked: it stays shown) */
    }
}
static uint32_t seance_leds(uint32_t *glow)
{
    uint32_t k, m = 0;
    *glow = 0;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_black(k) ? 9u : key_place(k);
        *glow |= (uint32_t)(!p || p == 3u || (p == 1u && sv.take > sv_oldest()) || (p == 2u && sv.take + 1u < se.tw)) << k;
        m |= (uint32_t)(!p && sh.on) << k;
    }
    return m;
}
static uint32_t seance_to(void) { return sv.to ? sv.to - 1u : hold_room(); }
static void seance_knob(uint32_t slot, int32_t s)
{
    if (slot == 3u) {
        uint32_t id = seance_to();
        sv.to = (uint8_t)(clamp((int32_t)(id < PB_N ? id : 0u) + s, 0, PB_N - 1) + 1);
        return;
    }
    if (!sv.have)
        return;
    if (slot == 0u)
        sv.start = (uint32_t)clamp((int32_t)sv.start + accel(EN_K1, s, (int32_t)sv.total), 0, sv.total ? (int32_t)sv.total - 1 : 0);
    else if (slot == 1u)
        sv.len_s = (uint8_t)clamp((int32_t)sv.len_s + s, 1, NSTEP);
    else if (sv.run) {
        ui_message("IT IS ON YOUR BEAT");
        return;
    } else {                                            /* the same place in it, at the other speed */
        uint32_t i;
        for (i = 0; i + 1u < sv.n && sv.k[i] < sv.start; i++)
            ;
        sv.bpm = (uint8_t)clamp((int32_t)sv.bpm + accel(EN_K1 + 2u, s, 200), 40, 240);
        sv_fit();
        if (sv.start)
            sv.start = sv.k[i];
    }
    sv.touched = 1;
    sv_again(0);
}
/* OCT+, asked if need be: the pattern as it was heard, into pattern id */
static void seance_put(uint32_t id)
{
    chain_pattern_t *q = &kept_idea.next;
    uint32_t i, j, n = 0, m = sv_hear_mask();
    pb_capture(q);
    for (i = 0; i < NTRK; i++) {
        if (!(m >> i & 1u))
            continue;
        memcpy(q->step[i], mu_buf[sv.cur][i], sizeof q->step[i]);
        q->timing[i][0] = sv.len_s;                     /* LEN DIV SWING (GATE stays) */
        q->timing[i][1] = 2;
        if (!sv.run)
            q->timing[i][2] = 0;
        q->qnt[i] = sv.tight;
    }
    for (i = 0; i < q->motion.count; i++) {             /* (no automation of steps that are gone) */
        motion_event_t e = q->motion.event[i];
        if (!(m >> (e.place >> 6) & 1u))
            q->motion.event[n++] = e;
    }
    for (j = n; j < MOTION_MAX; j++)
        memset(&q->motion.event[j], 0, sizeof q->motion.event[j]);
    q->motion.count = (uint8_t)n;
    sv.to = 0;
    hold_send_to(id);
}
static void seance_keep(void)
{
    uint32_t id = seance_to();
    if (!sv.have || !sv.mask) {
        ui_message(sv.have ? "NO NOTES IN THERE" : "PLAY SOMETHING FIRST");
        return;
    }
    if (chain_busy() || (!sv.run && transport_busy())) {
        ui_message(chain_busy() ? "STOP THE SONG FIRST" : "STOP TO KEEP IT");
        return;
    }
    if (id >= PB_N) {
        ui_message("PICK ONE: KNOB 4");                 /* (all 64 are full) */
        return;
    }
    sv_hush();
    if (bank_used(id) || (id == pb.cur && !bank_blank()))
        confirm_open(CF_SEANCE, id);
    else
        seance_put(id);
}
/* it was written (hold.c), stopped: a take with a speed of its own: "SET 74 BPM?" */
static void seance_kept(void)
{
    if (seance_on() && !sv.run && !song.g[G_CLOCK] && sv.bpm != song.g[G_BPM])
        confirm_open(CF_SEANCE_BPM, sv.bpm);
}
static void seance_back(void)                           /* OCT- */
{
    if (sh.on)
        sv_hush();
    else
        go_home();
}
