/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.5 through the UI's and the sequencer's own code: HOME > SEANCE (seance.c, seance_ui.c). The jams are played on
 * the keys, unevenly as hands do, and what comes back is timed at the sequencer's MIDI OUT against them */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FLASH 1
#define UI_TEST_FLASH "banks_flash.h"
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ui_test.c"
static int32_t peak;
static double now;                                      /* seconds rendered */
typedef struct { double t; uint32_t ch, n; int on; } out_t;
static out_t ev[4096]; static uint32_t nev, mo_seen;
static void render(uint32_t n)
{
    int32_t o[2 * CTL]; uint32_t i, k;
    for (; n; n -= k) {
        k = n < CTL ? n : CTL; mix_block(o, k);
        for (i = 0; i < 2u * k; i++) { int32_t a = o[i] < 0 ? -o[i] : o[i]; if (a > peak) peak = a; }
        for (; mo_seen != mo_w; mo_seen++) { uint32_t p = midi_out_q[mo_seen % MQ], s = p >> 8 & 0xF0u; if ((s == 0x90u || s == 0x80u) && nev < 4096u) ev[nev++] = (out_t){now, p >> 8 & 15u, p >> 16 & 127u, s == 0x90u}; }
        mo_r = mo_w; now += (double)k / FS;
    }
}
static void run_ms(uint32_t ms) { uint32_t i; for (i = 0; i < ms / 16u; i++) { frame(); render(FS * 16u / 1000u); } }
static void tap(uint32_t k) { key_down(k); frame(); key_up(k); frame(); }
static double rnd(void) { return (rand() + .5) / (RAND_MAX + 1.0); }
static double gauss(void) { return sqrt(-2 * log(rnd())) * cos(6.283185 * rnd()); }
static void fresh(void)
{
    uint32_t i;
    seq_stop(); ui_power_on(); hn.amt = 0; song.master_q12 = 1024; song.sel = 0; song.rec = 0; usb.config = 1; seq_out = 1; ui_prefs2 |= PREF_SEQ_OUT >> 16;
    for (i = 0; i < NTRK; i++) { trk[i].eng_req = 0; apply_preset_to(&trk[i], 0); track_defaults_steps(&trk[i]); trk[i].p[P_SLEN] = 16; trk[i].p[P_SDIV] = 2; trk[i].p[P_VOICE] = V_POLY; trk[i].p[P_AMODE] = 0; trk[i].p[P_QUANT] = 0; }
    for (i = 0; i < PB_N; i++) if (bank_stored(i)) bank_write(i, 0);
    bank_forget(); memset(&se, 0, sizeof se); memset(&sv, 0, sizeof sv); kept_idea.id = kept_idea.undo = kept_idea.to = kept_idea.at = kept_idea.next_at = 0; song.g[G_BPM] = 80; go_home(); run_ms(64); nev = 0;
}
/* what hands do: down and up times on keys, rendered to the sample block, the panel looked at every 16 ms */
static void host_midi_msg(uint32_t st, uint32_t d1, uint32_t d2) { midi_enqueue(st >> 4 | st << 8 | d1 << 16 | d2 << 24, 1); render(CTL); }
typedef struct { double t; uint32_t k; int on; } act_t;
static act_t act[4096]; static uint32_t nact;
static void add(double t, double len, uint32_t k) { uint32_t i; for (i = 0; i < nact; i++) if (!act[i].on && act[i].k == k && act[i].t > t - .02) act[i].t = t - .02;   /* (a key goes up before it goes down again) */ act[nact++] = (act_t){t, k, 1}; act[nact++] = (act_t){t + len, k, 0}; }
static int by_t(const void *a, const void *b) { double d = ((const act_t *)a)->t - ((const act_t *)b)->t; return d < 0 ? -1 : d > 0 ? 1 : ((const act_t *)a)->on - ((const act_t *)b)->on; }
static void play_acts(void)
{
    double t0 = now, fr = now; uint32_t i = 0;
    qsort(act, nact, sizeof *act, by_t);
    while (i < nact) {
        for (; i < nact && act[i].t <= now - t0; i++) { if (act[i].on) fm1_in.notes |= 1u << act[i].k; else fm1_in.notes &= ~(1u << act[i].k); render(CTL); }
        if (now - fr >= .016) { fr += .016; frame(); }
        render(CTL);
    }
    nact = 0;
}
typedef struct { int k, len; uint32_t key; } tn_t;
/* a melody with gaps, chords and long notes, at bpm, each finger sd ms off, the pace wandering */
static uint32_t jam(tn_t *o, double bpm, double sd, int steps, int chords)
{
    uint32_t n = 0; int k = 0; double g = 15 / bpm, t = .05, dr = 0; uint32_t key = 7;
    while (k < steps) {
        double r = rnd(), at = t + gauss() * sd / 1000, le; int d = r < .3 ? 1 : r < .75 ? 2 : r < .85 ? 3 : 4, l = rnd() < .7 ? d : 1 + rand() % d, c, m = chords && rnd() < .3 ? 3 : 1, i;
        if (k + d > steps) d = steps - k;
        if (l > d) l = d;
        key = (uint32_t)clamp((int32_t)key + rand() % 7 - 3, 2, 18);
        for (c = 0; c < m; c++) { double a2 = at + c * rnd() * .012; le = l * g * (.6 + .3 * rnd()); o[n++] = (tn_t){k, l, key + (uint32_t)c * 3u}; add(a2 < .001 ? .001 : a2, le < .05 ? .05 : le, key + (uint32_t)c * 3u); }
        for (i = 0; i < d; i++) { dr = dr * .98 + gauss() * .003; t += g * (1 + dr); }
        k += d;
    }
    return n;
}
static step_t kept[NTRK][NSTEP]; static int16_t kp[NTRK][P_COUNT];
static void mark(void) { uint32_t i; for (i = 0; i < NTRK; i++) { memcpy(kept[i], trk[i].step, sizeof kept[i]); memcpy(kp[i], trk[i].p, sizeof kp[i]); } }
static int same(void) { uint32_t i; for (i = 0; i < NTRK; i++) if (memcmp(kept[i], trk[i].step, sizeof kept[i]) || memcmp(kp[i], trk[i].p, sizeof kp[i])) return 0; return 1; }
static uint32_t held(void) { uint32_t i, j, n = 0; for (i = 0; i < NTRK; i++) for (j = 0; j < NVOICE; j++) n += trk[i].v[j].gate && trk[i].v[j].active; return n; }
static int ties_ok(const step_t *d, uint32_t len) { uint32_t i; for (i = 0; i < len; i++) if (d[i].time == ST_TIE && (!i || (d[i - 1u].time != ST_TIE && !(d[i - 1u].time == ST_NOTE && d[i - 1u].n)))) return 0; return 1; }
static int same_music(const step_t *a, const step_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) if (a[i].time != b[i].time || (a[i].time == ST_NOTE && memcmp(&a[i], &b[i], sizeof *a))) return 0; return 1; }
#define NOW(t) mu_buf[sv.cur][t]
static uint8_t was[sizeof se.ev]; static uint32_t was_w;
static void remember(void) { memcpy(was, se.ev, sizeof was); was_w = se.w; }
static int remembered(void) { return !memcmp(was, se.ev, sizeof was) && se.w == was_w; }
static void open_page(void) { go_title("SEANCE"); run_ms(48); }
static void note(uint32_t t, uint32_t i, uint32_t n, uint32_t ties) { step_t *s = &trk[t].step[i]; memset(s, 0, sizeof *s); s->time = ST_NOTE; s->n = 1; s->note[0] = (uint8_t)n; s->vel = 96; while (ties--) { ++s; memset(s, 0, sizeof *s); s->time = ST_TIE; } }
/* the gaps between the note-ons heard against those played: the worst and the mean, ms */
static double gaps(const out_t *a, const out_t *b, uint32_t n, double *mean)
{
    uint32_t i; double w = 0, m = 0;
    for (i = 1; i < n; i++) { double d = fabs((b[i].t - b[i - 1].t) - (a[i].t - a[i - 1].t)) * 1000; if (d > w) w = d; m += d; }
    *mean = n > 1u ? m / (n - 1) : 0;
    return w;
}
static uint32_t ons(out_t *d, uint32_t from, uint32_t ch) { uint32_t i, n = 0; for (i = from; i < nev; i++) if (ev[i].on && ev[i].ch == ch) d[n++] = ev[i]; return n; }

int main(void)
{
    int bad = 0, ok; uint32_t i, j, k, n, m;
    static tn_t o[600]; static out_t a[2048], b[2048]; static chain_pattern_t q, q0;
    BANKS_FLASH(); ui_power_on(); bank_boot(); srand(45);

    /* ---- nothing played ---- */
    fresh(); open_page(); mark(); ok = str_eq(cur_page()->title, "SEANCE") && !sv.have && !song.grid; press(B_OCTUP); ok &= !ui.confirm && same(); tap(white(0)); run_ms(2000); ok &= sv.have && sv.n == 1u && song.grid == 7u;
    bad += check("SEANCE: empty: the keys play, it listens, and shows what came when the hands are still", ok);

    /* ---- THE ONE THAT MATTERS: stopped, playing freely, no REC, on HOME ---- */
    { static const double BPM[8] = {62, 74, 88, 97, 110, 71, 123, 80}; double worst = 0, mean = 0, x, wall = 0; uint32_t miss = 0, wrote = 0, lost = 0, late = 0, order = 0; int keepok = 1, bpmok = 0;
      for (j = 0; j < 40u; j++) {
        double bpm = BPM[j % 8u] + rnd() * 3; uint32_t na, nb, L;
        fresh(); mark(); n = jam(o, bpm, 14, 32 + (int)(j % 3u) * 16, j & 1); play_acts(); run_ms(700); na = ons(a, 0, 0); wrote += !same() || song.playing;
        lost += na != n || se.w != n || se.tw != 1u;
        remember(); open_page(); ok = sv.have && !sv.run && sv.n == n && sv.k[0] == 0u;
        miss += !ok; m = nev; tap(white(0)); ok = sh.on && sh.solo && !song.playing;
        run_ms((uint32_t)(sv.len_s * 15000u / sv.bpm) - 48u); nb = ons(b, m, 0); miss += !ok;
        /* a chord's fingers sound together: by their first */
        { static out_t a1[2048], b1[2048]; uint32_t x1 = 0, x2 = 0; for (i = 0; i < na; i++) if (!i || a[i].t - a[i - 1].t > .03) a1[x1++] = a[i]; for (i = 0; i < nb; i++) if (!i || b[i].t - b[i - 1].t > .001) b1[x2++] = b[i];
          for (i = 0; i < na && i < nb; i++) { for (k = i > 3u ? i - 3u : 0u; k < nb && k < i + 4u && b[k].n != a[i].n; k++) ; order += k == nb || k == i + 4u; }
          if (x1 != x2 || na != nb) { late++; printf("        (jam %u at %.0f, read as %u: %u played, %u heard; %u, %u groups)\n", j, bpm, sv.bpm, na, nb, x1, x2); } else { x = gaps(a1, b1, x1, &mean); if (x > worst) worst = x; wall += mean / 40; } }
        tap(white(0)); ok = !sh.on; run_ms(32); ok &= !held(); miss += !ok; bpmok += abs((int)sv.bpm - (int)(bpm + .5)) <= 3;
        memcpy(kept, NOW(0), sizeof kept[0]); L = sv.len_s; k = sv.bpm; wrote += !remembered();
        press(B_OCTUP); if (k != 80u) { keepok &= ui.confirm == CF_SEANCE_BPM; press(B_OCTUP); } frame();
        keepok &= bank_stored(0) && !bank_fetch(0, &q) && same_music(q.step[0], kept[0], NSTEP) && q.timing[0][0] == (int16_t)L && song.g[G_BPM] == (int16_t)k && pb.cur == 0u && same_music(trk[0].step, kept[0], NSTEP) && remembered();
        m = nev; seq_start(); render(CTL); run_ms((uint32_t)(L * 15000u / k) - 48u); nb = ons(a, m, 0); { uint32_t nc = ons(b, 0, 0); (void)nc; keepok &= nb == na; } seq_stop(); render(CTL * 4u);
      }
      printf("        (40 jams, 14 ms off here and there: gaps heard against played: %.1f ms on average, %.0f at the worst; the speed itself found in %d)\n", wall, worst, bpmok);
      bad += check("SEANCE: stopped, playing freely, never armed: every note remembered, nothing written, first note step 1", !lost && !wrote && !miss);
      bad += check("SEANCE: .. HEAR: every note once, in order, no gap more than 60 ms from the one played", !late && !order && worst < 60 && wall < 14);
      bad += check("SEANCE: .. OCT+: the pattern is what was heard; the speed asked for; PLAY plays it", keepok); }

    /* ---- the speed ---- */
    fresh(); n = jam(o, 74, 14, 32, 1); play_acts(); run_ms(300); remember(); open_page(); memcpy(kept, NOW(0), sizeof kept[0]); k = sv.bpm; { uint32_t l = sv.len_s; ok = 1; for (i = 0; i < 30u; i++) turn(EN_K3, 1); ok &= sv.bpm == k + 30u && memcmp(kept, NOW(0), sizeof kept[0]); for (i = 0; i < 60u; i++) turn(EN_K3, -1); for (i = 0; i < 30u; i++) turn(EN_K3, 1); ok &= sv.bpm == k && sv.len_s == l && !memcmp(kept, NOW(0), sizeof kept[0]) && remembered(); }
    bad += check("SEANCE: SPEED 30 up, 60 down, 30 up: the very same steps again, nothing lost", ok);
    for (i = 0, ok = 0; i < NSTEP; i++) ok += step_nudge(&NOW(0)[i]) != 0; tap(white(3)); for (i = 0, m = 0; i < NSTEP; i++) m += step_nudge(&NOW(0)[i]) != 0; ok = ok > 4 && !m && sv.tight; press(B_OCTUP); if (ui.confirm) press(B_OCTDN); ok &= !bank_fetch(0, &q) && q.qnt[0] == 1u && song.g[G_BPM] == 80; tap(white(3)); ok &= !sv.tight && !memcmp(kept, NOW(0), sizeof kept[0]);
    press(B_OCTUP); if (ui.confirm) press(B_OCTDN); ok &= !bank_fetch(1, &q) && q.qnt[0] == 0u;
    bad += check("SEANCE: key 4: TIGHT on the steps (QUANTIZE ON in the pattern), LOOSE as played; NO keeps the FM-1's BPM", ok);

    /* ---- never over a pattern without asking ---- */
    fresh(); for (i = 0; i < 16u; i += 4u) note(1, i, 40 + i, 1); pb_capture(&q0); bank_write(5, &q0); mark(); jam(o, 90, 10, 32, 0); play_acts(); run_ms(300); open_page(); memcpy(kept, NOW(0), sizeof kept[0]);
    turn(EN_K4, 5); ok = seance_to() == 5u; press(B_OCTUP); ok &= ui.confirm == CF_SEANCE && ui.confirm_trk == 5u; press(B_OCTDN); ok &= !ui.confirm && !bank_fetch(5, &q) && same_music(q.step[1], q0.step[1], NSTEP) && !q.step[0][0].n && ui.act == 4u;
    press(B_OCTUP); press(B_OCTUP); if (ui.confirm == CF_SEANCE_BPM) press(B_OCTDN); ok &= !bank_fetch(5, &q) && same_music(q.step[0], kept[0], NSTEP); for (i = 0; i < NSTEP; i++) ok &= !q.step[1][i].n;
    bad += check("SEANCE: TO a pattern with notes: asked; OCT-: as it was; OCT+: replaced by the jam alone", ok);
    hold(B_SAVE); ok = !bank_fetch(5, &q) && same_music(q.step[1], q0.step[1], NSTEP) && !q.step[0][0].n && trk[1].step[0].n == 1u; bad += check("SEANCE: SAVE held: what was in that pattern is back; the live steps untouched", ok);
    press(B_OCTUP); if (ui.confirm) press(B_OCTDN); ok = bank_stored(0); hold(B_SAVE); ok &= !bank_stored(0); bad += check("SEANCE: SAVE held after an empty one: empty again", ok);
    for (i = 0; i < PB_N; i++) if (!bank_stored(i)) bank_write(i, &q0); go_title("SEANCE"); run_ms(48); press(B_OCTUP); ok = !ui.confirm; for (i = 0; i < PB_N; i++) ok &= !bank_fetch(i, &q) && same_music(q.step[1], q0.step[1], NSTEP); turn(EN_K4, 1); press(B_OCTUP); ok &= ui.confirm == CF_SEANCE; press(B_OCTDN);
    bad += check("SEANCE: all 64 full: nothing written; one picked is asked about", ok);

    /* ---- takes ---- */
    fresh(); jam(o, 74, 12, 32, 1); play_acts(); m = se.w; run_ms(4600); for (j = 0; j < 5u; j++) { tap(white(j)); run_ms(300); tap(white(j + 2u)); run_ms(5000); } remember(); open_page(); ok = se.tw == 6u && sv.take == 5u && sv.n == 2u; for (i = 0; i < 5u; i++) tap(white(1)); ok &= sv.take == 0u && sv.n == m && sv.k[0] == 0u && remembered(); tap(white(1)); ok &= sv.take == 0u; tap(white(2)); ok &= sv.take == 1u && sv.n == 2u;
    bad += check("SEANCE: a pause of 4 s begins a take; OLDER and NEWER; noodling after a good one leaves it whole", ok);
    run_ms(4000); key_down(white(8)); run_ms(100); key_up(white(8)); run_ms(3000); ok = sv.take == 1u && se.w == was_w; bad += check("SEANCE: with a take shown its keys are silent and are not remembered", ok);
    go_title("ENV"); run_ms(48); tap(white(8)); run_ms(100); open_page(); ok = sv.take == se.tw - 1u && se.w == was_w + 1u; bad += check("SEANCE: on any other page they are; the page opens on the newest", ok);

    /* ---- 64 steps of 4 notes, then as many again ---- */
    fresh(); for (i = 0; i < 64u; i++) for (j = 0; j < 4u; j++) add(.05 + i * 15.0 / 90 + gauss() * .008 + j * .002, .12, 2u + (i * 5u + j * 4u) % 12u + (j > 1u ? 12u : 0u)); play_acts(); ok = se.w == 256u; run_ms(4700);
    for (i = 0; i < 250u; i++) { tap(white(i % 9u)); render(1000); } run_ms(500); open_page(); while (sv.take > sv_oldest()) tap(white(1)); m = 0; for (i = 0; i < 64u; i++) m += NOW(0)[i].n; printf("        (%u notes, speed %u, %u steps, %u notes in the pattern)\n", sv.n, sv.bpm, sv.total, m);
    ok &= sv.n == 256u && sv.len_s == 64u && m >= 250u; press(B_OCTUP); if (ui.confirm) press(B_OCTDN); ok &= !bank_fetch(0, &q) && same_music(q.step[0], NOW(0), NSTEP);
    bad += check("SEANCE: 64 steps of 4 notes each are whole, 250 notes of noodling later, and fit the pattern", ok);
    for (i = 0; i < NTRK; i++) for (j = 0; j < NSTEP; j++) { trk[i].step[j].time = ST_NOTE; trk[i].step[j].n = 4; for (k = 0; k < 4u; k++) trk[i].step[j].note[k] = (uint8_t)(40 + (j * 7u + k * 5u + i) % 50u); step_set_nudge(&trk[i].step[j], (int)(j % 15u) - 7); } pb_capture(&q); ok = !bank_write(9, &q) && !bank_fetch(9, &q0) && same_music(q0.step[3], q.step[3], NSTEP); bad += check("SEANCE: 4 notes on each of the 64 steps of all four tracks: the bank holds even that", ok);

    /* ---- more than 64 steps ---- */
    fresh(); n = jam(o, 100, 8, 150, 0); play_acts(); run_ms(300); open_page(); ok = sv.total > 140u && sv.len_s == 64u && sv.start + 64u >= sv.total && !(sv.start & 15u); printf("        (%u steps: the part begins at %u)\n", sv.total, sv.start + 1u); while (sv.start) turn(EN_K1, -1); for (i = 0; i < 4u; i++) turn(EN_K1, 1); ok &= sv.start == 4u; for (i = 0, m = 0; i < sv.n; i++) if (sv.k[i] >= 4u && sv.k[i] < 68u) { m++; ok &= NOW(0)[sv.k[i] - 4u].n && NOW(0)[sv.k[i] - 4u].note[NOW(0)[sv.k[i] - 4u].n - 1u] == (sv_ev(i)->note & 127u); } turn(EN_K2, -40); ok &= m > 20u && sv.len_s < 64u;
    for (i = 0; i < 70u; i++) turn(EN_K2, 1); ok &= sv.len_s == 64u; bad += check("SEANCE: a long jam: its last 64 steps; START picks any other part, LENGTH up to 64", ok);

    /* ---- long holds, a low note under a melody, chords let go one by one ---- */
    fresh(); add(.05, 3.9, white(0)); for (i = 1; i < 8u; i++) add(.05 + i * .5 + gauss() * .01, .3, white(8u + i % 4u)); play_acts(); run_ms(300); open_page(); { uint32_t g = 0; const step_t *s = NOW(0); for (i = 0; i < sv.len_s; i++) g += s[i].n; ok = s[0].n == 1u && s[0].note[0] == 53u && s[1].time == ST_TIE && g == 8u && ties_ok(s, 64) && se.ev[0].len > 3.8 * FS / CTL; }
    bad += check("SEANCE: a low note held under a melody: held up to the next note (as recording does), its real length remembered", ok);
    fresh(); for (i = 0; i < 4u; i++) for (j = 0; j < 3u; j++) add(.05 + i * 1.6 + j * .01, 1.45 + j * .05, white(j * 2u + i)); play_acts(); run_ms(200); open_page(); { const step_t *s = NOW(0); uint32_t c = 0, t = 0; for (i = 0; i < sv.len_s; i++) { c += s[i].n == 3u; t += s[i].time == ST_TIE; } ok = c == 4u && t > 8u && ties_ok(s, 64); j = sv.k[3]; for (i = 0; i < 2u; i++) turn(EN_K1, 1); s = NOW(0); ok &= s[0].n == 3u && s[1].time == ST_TIE && step_on(&s[j - 2u]) && ties_ok(s, 64); }
    bad += check("SEANCE: held chords: whole and tied; START in the middle of one: it is held from step 1", ok);
    fresh(); key_down(white(3)); render(FS); open_page(); ok = sv.n == 1u && sv.len[0] > 2u; k = held(); key_up(white(3)); run_ms(200); ok &= k && !held() && se.ev[0].len != SE_HELD; bad += check("SEANCE: opened with a key still down: shown so far, let go as ever", ok);

    /* ---- the arp, MIDI, two tracks, the drone ---- */
    fresh(); trk[0].p[P_AMODE] = AM_UP; trk[0].p[P_ARATE] = 2; trk[0].p[P_AOCT] = 1; for (j = 0; j < 3u; j++) add(.05 + j * .003, 3.0, white(j * 2u)); play_acts(); run_ms(300); trk[0].p[P_AMODE] = 0; open_page(); { const step_t *s = NOW(0); for (i = 0, m = 0; i < 16u; i++) m += s[i].n == 1u; ok = sv.n >= 14u && abs((int)sv.bpm - 80) <= 1 && m >= 14u && s[0].note[0] != s[1].note[0] && s[0].note[0] == s[3].note[0]; }
    bad += check("SEANCE: the arp: the notes it played, each on its step, at the FM-1's speed", ok);
    fresh(); for (i = 0; i < 8u; i++) { host_midi_msg(0x91u, 60 + i, 90); render(FS / 5); host_midi_msg(0x81u, 60 + i, 0); render(FS / 20); } run_ms(200); open_page(); ok = sv.n == 8u && sv.mask == 2u && NOW(1)[0].note[0] == 60u && !NOW(0)[0].n; bad += check("SEANCE: MIDI on channel 2: remembered for track 2", ok);
    fresh(); song.g[G_KMODE] = 1; song.g[G_KTRK] = 2; tap(white(2)); run_ms(300); tap(white(4)); run_ms(300); song.g[G_KMODE] = 0; open_page(); ok = sv.mask == 5u && se.w == 4u && NOW(0)[0].n && NOW(2)[0].n; m = nev; tap(white(0)); run_ms(500); for (i = m, k = 0; i < nev; i++) k |= ev[i].on ? 1u << ev[i].ch : 0u; ok &= k == 5u; tap(white(0)); bad += check("SEANCE: KEYS LAYER: both tracks' notes, heard and kept together", ok);

    /* ---- the sequencer running ---- */
    fresh(); for (i = 0; i < 16u; i += 4u) note(1, i, 40 + i, 1); note(0, 2, 70, 0); note(0, 9, 71, 0); mark(); seq_start(); { double st = 15.0 / 80, t0; static const uint8_t AT[9] = {5, 7, 8, 12, 15, 16, 18, 21, 30}; t0 = now; (void)t0; for (i = 0; i < 9u; i++) add((16 + AT[i]) * st + gauss() * .012, st * .7, white(i % 5u)); play_acts(); ok = same() && song.playing; open_page(); run_ms(1600); ok &= sv.have && sv.run && sv.n == 9u && sv.len_s == 32u && !sv.start && sv.mask == 1u; for (i = 0; i < 9u; i++) ok &= sv.k[i] == AT[i] && NOW(0)[AT[i]].n == 1u; }
    bad += check("SEANCE: the sequencer running, from step 6 on and over the pattern's end: every note on the step it was played at", ok);
    remember(); m = trk[1].seq_idx; { uint32_t drift = 0, t; tap(white(0)); ok = sh.on == 1u && !sh.solo && song.playing; for (t = 0; t < 60u; t++) { run_ms(100); drift += trk[0].seq_idx % 16u != trk[1].seq_idx || same() == 0; } nev = 0; run_ms(6200); n = ons(a, 0, 0); ok &= n >= 9u; tap(white(0)); ok &= !sh.on; for (t = 0; t < 20u; t++) { run_ms(50); drift += trk[0].seq_idx != trk[1].seq_idx || trk[0].seq_pos != trk[1].seq_pos; } ok &= !drift && remembered(); }
    bad += check("SEANCE: HEAR while it runs: in time with the others, and the track's own steps in time again after", ok);
    memcpy(kept[2], NOW(0), sizeof kept[2]); press(B_OCTUP); ok = kept_idea.id == 1u && !ui.confirm && !bank_stored(0); go_title("CLOCK"); seq_stop(); run_ms(6000); ok &= !kept_idea.id && !bank_fetch(0, &q) && same_music(q.step[0], kept[2], NSTEP) && same_music(q.step[1], kept[1], NSTEP) && q.timing[0][0] == 32 && q.timing[1][0] == 16 && !ui.confirm && trk[0].step[2].note[0] == 70;
    bad += check("SEANCE: kept while it runs: written after STOP, the other tracks with it; no BPM asked", ok);
    fresh(); trk[0].p[P_SDIV] = 1; trk[0].p[P_SLEN] = 12; trk[1].p[P_SDIV] = 1; trk[1].p[P_SLEN] = 12; note(1, 0, 50, 0); song.g[G_SWING] = 20; seq_start(); run_ms(3000); tap(white(3)); run_ms(300); tap(white(5)); run_ms(1000); open_page(); run_ms(1000); { uint32_t drift = 0, t; for (t = 0; t < 12u; t++) { tap(white(0)); run_ms(170 + t * 90u); tap(white(0)); run_ms(60); drift += sh.on || trk[0].seq_idx != trk[1].seq_idx || trk[0].seq_pos != trk[1].seq_pos; } ok = sv.run && !drift; } seq_stop();
    bad += check("SEANCE: .. over 1/8 steps with SWING, heard and stopped 12 times: not a sample out of time", ok);

    /* ---- what is there works on ---- */
    fresh(); jam(o, 90, 10, 16, 0); play_acts(); run_ms(200); seq_start(); run_ms(200); open_page(); run_ms(1700); ok = sv.have && !sv.run; tap(white(0)); ok &= !sh.on; press(B_OCTUP); ok &= !ui.confirm && !bank_stored(0); seq_stop(); run_ms(32); tap(white(0)); ok &= sh.solo; transport_req = 1; run_ms(200); ok &= !sh.on && song.playing && !solo_beat; seq_stop(); tap(white(0)); run_ms(300); press(B_OCTDN); ok &= !sh.on && seance_on(); press(B_OCTDN); ok &= ui.home; run_ms(100); ok &= !held() && !solo_beat;
    bad += check("SEANCE: a free take waits for STOP; PLAY ends what is heard; OCT- stops it, then HOME", ok);
    fresh(); jam(o, 90, 10, 16, 0); play_acts(); run_ms(200); open_page(); tap(white(0)); run_ms(300); go_title("MUTATE"); run_ms(64); ok = !sh.on && !sh.solo && !held() && !solo_beat; jam(o, 90, 5, 8, 0); nact = 0; open_page(); ok &= sv.have; press(B_HOME); frame(); ok &= str_eq(cur_page()->title, "HAUNT"); bad += check("SEANCE: another page: silence; it is between MUTATE and HAUNT", ok);
    for (i = 0, ok = 1; i < 6u; i++) { ui.force = 1; fresh(); if (i) { jam(o, 60 + i * 20, 10, (int)(i * i * 12u), 1); play_acts(); run_ms(200); } open_page(); if (i & 1u) tap(white(0)); for (k = 0; k < 8u; k++) { ui.msg_t = 0; ui.force = 1; ui_draw(); } ok &= (sv.have != 0) == (i != 0); }
    bad += check("SEANCE: drawn empty, and with takes of 12 to 300 steps", ok);

    /* ---- anything, in any order ---- */
    { uint32_t stuck = 0, wrote = 0, e, asked = 0; peak = 0;
      static const uint8_t ENG[5] = {0, 5, 11, 14, 16};
      for (e = 0; e < 5u; e++) { fresh(); trk[0].eng_req = ENG[e]; apply_preset_to(&trk[0], 0); trk[0].p[P_VOICE] = (int16_t)(e % 4u); note(0, 0, 50, 3); note(1, 4, 44, 5); note(1, 12, 47, 0); song.g[G_HAND] = (int16_t)(e * 30u); hn.amt = (uint8_t)(e * 20u);
        for (i = 0; i < 1500u; i++) { uint32_t r = rng() % 100u; mark();
          if (r < 30u) tap(white(rng() % 5u)); else if (r < 38u) { transport_req = song.playing ? 2 : 1; } else if (r < 44u) go_title(rng() % 2u ? "CLOCK" : "MUTATE");
          else if (r < 50u) go_home(); else if (r < 68u) go_title("SEANCE"); else if (r < 71u) song.sel = (uint8_t)(rng() % 3u); else if (r < 84u) turn(EN_K1 + rng() % 4u, (int32_t)(rng() % 19u) - 9);
          else if (r < 88u) trk[0].p[P_AMODE] = (int16_t)(rng() % 3u ? 0 : AM_UP), kp[0][P_AMODE] = trk[0].p[P_AMODE]; else if (r < 94u) { press(B_OCTUP); asked += ui.confirm != 0; if (ui.confirm) press(rng() % 2u ? B_OCTUP : B_OCTDN); if (ui.confirm) press(rng() % 2u ? B_OCTUP : B_OCTDN); } else if (r < 96u) hold(B_SAVE); else press(B_OCTDN);
          run_ms(16u + rng() % 300u);
          for (j = 0; j < NTRK; j++) { wrote += trk[j].p[P_SLEN] < 1 || trk[j].p[P_SLEN] > 64; if (sv.have && seance_on()) wrote += !ties_ok(NOW(j), sv.len_s); }
          if (rng() % 12u == 0u) { seq_stop(); transport_req = 0; mutate_end(); sv_hush(); trk[0].p[P_AMODE] = 0; run_ms(64); stuck += held() || solo_beat; } }
        seq_stop(); mutate_end(); sv_hush(); trk[0].p[P_AMODE] = 0; run_ms(64); stuck += held(); }
      printf("        (7500 random moves on 5 engines: %u notes stuck, %u broken steps, asked %u times, peak %d)\n", stuck, wrote, asked, peak);
      bad += check("SEANCE: 7500 random moves: no stuck note, no broken step, no broken sample", !stuck && !wrote && peak <= 32768); }
    puts(bad ? "SEANCE TEST FAILED" : "seance tests passed");
    return bad != 0;
}
