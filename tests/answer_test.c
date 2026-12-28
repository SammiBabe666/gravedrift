/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 3.3: HOME > ANSWER (answer.c, answer_ui.c) through the UI's own code and a flash that is one. First: the phrase
 * is never written, nothing at all is until it is kept; then each kind of answer, ties, scale; the keep, its question, the
 * undo; a pattern of the banks; while playing: phrase then answer, the same sound kept as heard; no stuck note after
 * anything (random presses, pages, tracks, PLAY, keeps, undos). ANSWER_WAV=dir: a phrase and each kind of answer */
#define DREAM_TEST_NO_MAIN 1
#define FELUCCA_FLASH 1
#define UI_TEST_FLASH "banks_flash.h"
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "dream_test.c"
static uint32_t hsum;
static int32_t peak;
static FILE *wf;
static void render(uint32_t n)
{
    int32_t o[2 * CTL]; uint32_t i, k;
    for (; n; n -= k) {
        k = n < CTL ? n : CTL; mix_block(o, k);
        for (i = 0; i < 2u * k; i++) { int32_t a = o[i] < 0 ? -o[i] : o[i]; if (a > peak) peak = a; hsum = (hsum ^ (uint32_t)o[i]) * 16777619u; }
        if (wf) for (i = 0; i < k; i++) wav_put(wf, o[2 * i], o[2 * i + 1]);
    }
}
static void run_ms(uint32_t ms) { uint32_t i; for (i = 0; i < ms / 16u; i++) { frame(); render(FS * 16u / 1000u); } }
static void key(uint32_t k) { key_down(k); frame(); key_up(k); frame(); }
static void note(track_t *t, uint32_t i, uint32_t n, uint32_t ties)
{
    step_t *s = &t->step[i]; memset(s, 0, sizeof *s); s->time = ST_NOTE; s->n = 1; s->note[0] = (uint8_t)n; s->vel = 96;
    while (ties--) { ++s; memset(s, 0, sizeof *s); s->time = ST_TIE; }
}
static void fresh(uint32_t e)                /* four empty tracks; e: track 1's engine */
{
    uint32_t i;
    answer_end(); ui_power_on(); hn.amt = 0; song.master_q12 = 4096;
    for (i = 0; i < NTRK; i++) { track_defaults_steps(&trk[i]); trk[i].p[P_SLEN] = 16; trk[i].p[P_SDIV] = 2; }
    trk[0].eng_req = (uint8_t)e; apply_preset_to(&trk[0], 0); trk[0].p[P_VOICE] = V_POLY; trk[0].p[P_SCALE] = 0; trk[0].p[P_ROOT] = 0;
    bank_forget(); undo.trk = 0; memset(&aw, 0, sizeof aw); go_title("ANSWER"); run_ms(64);
}
static void phrase(void) { note(&trk[0], 0, 50, 3); note(&trk[0], 4, 53, 0); note(&trk[0], 6, 57, 1); note(&trk[0], 10, 56, 0); note(&trk[0], 12, 50, 3); }
static step_t kept[NTRK][NSTEP]; static int16_t kp[NTRK][P_COUNT];
static void keep(void) { uint32_t i; for (i = 0; i < NTRK; i++) { memcpy(kept[i], trk[i].step, sizeof kept[i]); memcpy(kp[i], trk[i].p, sizeof kp[i]); } }
static int same(void) { uint32_t i; for (i = 0; i < NTRK; i++) if (memcmp(kept[i], trk[i].step, sizeof kept[i]) || memcmp(&kp[i][P_SLEN], &trk[i].p[P_SLEN], 8)) return 0; return 1; }
static uint32_t count(const step_t *d, uint32_t p) { uint32_t i, n = 0; for (i = 0; i < p; i++) n += an_sounds(&d[i]) ? 1u + (uint32_t)__builtin_popcount(d[i].hit) : 0u; return n; }
static int ties_ok(const step_t *d, uint32_t p) { uint32_t i; for (i = 0; i < p; i++) if (d[i].time == ST_TIE && (!i || (d[i - 1u].time != ST_TIE && !an_sounds(&d[i - 1u])))) return 0; return 1; }
static uint32_t held(void) { uint32_t i, j, n = 0; for (i = 0; i < NTRK; i++) for (j = 0; j < NVOICE; j++) n += trk[i].v[j].gate && trk[i].v[j].active; return n; }

int main(void)
{
    int bad = 0, ok, o2; uint32_t i, j, k, n; const char *dir = getenv("ANSWER_WAV");
    static project_t a, b; static chain_pattern_t q;
    BANKS_FLASH(); ui_power_on(); bank_boot();

    fresh(0); ok = str_eq(cur_page()->title, "ANSWER") && song.grid == 4u; keep(); n = held(); key(white(0)); render(CTL * 4u);
    bad += check("ANSWER: in DREAM's place, its keys silent; no phrase: it says so, nothing happens", ok && same() && !aw.have && held() == n && !song.playing);

    /* ---- nothing written ---- */
    phrase(); keep(); project_capture(&a); ok = 1;
    for (i = 0; i < 12u; i++) { key(white(i % 8u)); run_ms(400); ok &= same() && aw.have == 1u; }
    seq_start(); for (i = 0; i < 40u; i++) { key(white(i % 9u)); run_ms(700); ok &= same(); } seq_stop();
    project_capture(&b);
    bad += check("ANSWER: 52 answers heard, stopped and playing: every step, LEN and the project as before, byte for byte", ok && !memcmp(&a, &b, sizeof a));

    /* ---- the kinds ---- */
    { uint32_t fail[8] = {0}, seen = 0, moved = 0;
      static const uint8_t SCL[4] = {0, 2, 5, 8};
      ok = 1;
      for (n = 0; n < 4000u; n++) {
        uint32_t p = 4u + 4u * (rng() % 8u), at = rng() % 3u, kind = n % 6u; step_t d[AN_MAX], last[AN_MAX]; track_t *t = &trk[0];
        track_defaults_steps(t); t->p[P_SLEN] = NSTEP; t->p[P_SCALE] = SCL[n / 6u % 4u]; t->p[P_ROOT] = (int16_t)(n % 12u);
        while (at < p) { uint32_t tie = rng() % 4u; if (at + tie >= p) tie = p - 1u - at; note(t, at, 40u + rng() % 40u, tie); if (rng() % 4u == 0u) { t->step[at].n = 3; t->step[at].note[1] = (uint8_t)(t->step[at].note[0] + 3u); t->step[at].note[2] = (uint8_t)(t->step[at].note[0] + 7u); } at += tie + 1u + rng() % 3u; }
        memcpy(kept[0], t->step, sizeof kept[0]);
        an_make(d, t, p, kind, 0);
        if (memcmp(kept[0], t->step, sizeof kept[0])) fail[0]++;
        if (!ties_ok(d, p)) fail[1]++;
        for (i = 0; i < p; i++) for (j = 0; d[i].time == ST_NOTE && j < d[i].n; j++) {
            if (d[i].note[j] < 24u || d[i].note[j] > 108u) fail[2]++;
            if (t->p[P_SCALE] > 0 && !(scale_mask(t) >> (d[i].note[j] + 120u - (uint32_t)t->p[P_ROOT]) % 12u & 1u)) fail[3]++; }
        if (kind == AN_SPARSE && count(d, p) > count(t->step, p)) fail[4]++;
        if (kind == AN_BUSY && count(d, p) < count(t->step, p)) fail[5]++;
        if (kind == AN_UP || kind == AN_DOWN || kind == AN_NEW) for (i = 0; i < p; i++) if (d[i].time != t->step[i].time) fail[6]++;
        if (kind == AN_BACK && t->p[P_SCALE] == 0) { uint32_t e = p, w = 0; step_t r[AN_MAX]; /* its own reversal, by events */
            while (e) { uint32_t s = e - 1u; while (s && t->step[s].time == ST_TIE) s--; for (j = s; j < e; j++) r[w++] = t->step[j]; e = s; }
            if (memcmp(r, d, p * sizeof *d)) fail[7]++; }
        memcpy(last, d, sizeof last); an_make(d, t, p, kind, 1); moved += memcmp(last, d, p * sizeof *d) != 0; seen++;
      }
      printf("        (%u phrases; faults: written %u, ties %u, range %u, scale %u, sparser %u, busier %u, rhythm %u, backward %u)\n", seen, fail[0], fail[1], fail[2], fail[3], fail[4], fail[5], fail[6], fail[7]);
      for (i = 0; i < 8u; i++) ok &= !fail[i];
      bad += check("ANSWER: 4000 phrases: the phrase untouched, ties on their notes, in the scale, each kind what it says", ok); }
    fresh(0); phrase(); ok = 1;
    for (k = 0; k < 6u; k++) { step_t l[AN_MAX]; o2 = 0; for (i = 0; i < 20u; i++) { key(white(k)); ok &= aw.have && aw.kind == k && memcmp(aw.step, trk[0].step, 16u * sizeof(step_t)); if (i) o2 += !memcmp(l, aw.step, sizeof l); memcpy(l, aw.step, sizeof l); } if (o2) printf("        key %u: %d repeats\n", k + 1u, o2); ok &= !o2; }
    bad += check("ANSWER: white keys 1..6, 20 times each: that kind, never the phrase, never the same twice running", ok);
    key(white(0)); { int up = aw.step[0].note[0] > 50u; key(white(1)); bad += check("ANSWER: HIGHER is higher, LOWER lower", up && aw.step[0].note[0] < 50u); }
    for (k = 0, i = 0; i < 80u; i++) { key(white(9)); k |= 1u << aw.kind; }
    bad += check("ANSWER: any other key: every kind comes", k == 63u);
    /* one held note, one note a step, drums */
    fresh(0); note(&trk[0], 0, 45, 15); ok = an_phrase() == 16u; for (k = 0; k < 6u; k++) { key(white(k)); ok &= aw.have && ties_ok(aw.step, 16) && count(aw.step, 16); }
    fresh(0); for (i = 0; i < 16u; i++) note(&trk[0], i, 45u + i % 5u, 0); for (k = 0; k < 6u; k++) for (j = 0; j < 6u; j++) { key(white(k)); ok &= aw.have && memcmp(aw.step, trk[0].step, 16u * sizeof(step_t)); }
    bad += check("ANSWER: one long held note, and a note on every step: every kind still answers", ok);
    fresh(ENGI_DRUM); for (i = 0; i < 16u; i += 4u) { trk[0].step[i].time = ST_NOTE; trk[0].step[i].hit = (uint8_t)(1u | i); } keep();
    key(white(0)); ok = !aw.have; for (k = 2; k < 6u; k++) for (i = 0; i < 10u; i++) { key(white(k)); ok &= aw.have && count(aw.step, 16) && same(); }
    bad += check("ANSWER: drums: HIGHER and LOWER say no; the other four answer", ok);

    /* ---- the phrase's length ---- */
    fresh(0); phrase(); ok = an_phrase() == 16u; for (i = 8; i < 16u; i++) step_clear(&trk[0].step[i]); ok &= an_phrase() == 8u;
    turn(EN_K1, 1); ok &= an_phrase() == 12u; turn(EN_K1, -1); turn(EN_K1, -1); ok &= an_phrase() == 4u; for (i = 0; i < 12u; i++) turn(EN_K1, 1); ok &= an_phrase() == 32u;
    bad += check("ANSWER: the phrase is found; KNOB 1 changes it, 4 .. 32", ok);

    /* ---- kept ---- */
    fresh(0); phrase(); keep(); key(white(0)); run_ms(200); { step_t w[AN_MAX]; memcpy(w, aw.step, sizeof w); press(B_OCTUP);
      ok = !ui.confirm && !aw.have && trk[0].p[P_SLEN] == 32 && !memcmp(trk[0].step, kept[0], 16u * sizeof(step_t)) && !memcmp(&trk[0].step[16], w, 16u * sizeof(step_t));
      for (i = 1; i < NTRK; i++) ok &= !memcmp(kept[i], trk[i].step, sizeof kept[i]);
      bad += check("ANSWER: OCT+ keeps it right after the phrase, LEN 32; the phrase and the other tracks untouched", ok); }
    hold(B_SAVE); bad += check("ANSWER: SAVE held: all of it back, LEN too", same());
    hold(B_SAVE); key(white(1)); key(white(2)); { step_t w[NSTEP]; memcpy(w, trk[0].step, sizeof w); press(B_OCTUP); ok = ui.confirm == CF_ANSWER; press(B_OCTDN); ok &= !ui.confirm && !memcmp(w, trk[0].step, sizeof w) && aw.have; }
    bad += check("ANSWER: something there already: it asks; OCT- leaves it, the answer still there", ok);
    turn(EN_K4, 1); press(B_OCTUP); press(B_OCTUP); bad += check("ANSWER: .. OCT+ replaces it, the phrase stays", !ui.confirm && !aw.have && !memcmp(trk[0].step, kept[0], 16u * sizeof(step_t)) && ties_ok(trk[0].step, 32));
    fresh(0); phrase(); keep(); key(white(3)); go_title("CLOCK"); frame(); go_title("ANSWER"); frame(); ok = !aw.have && same(); press(B_OCTUP); ok &= same();
    key(white(3)); track_select(1); frame(); ok &= !aw.have && !an.live && same();
    bad += check("ANSWER: the page left, or another track: the answer is gone, nothing written", ok);

    /* ---- a pattern ---- */
    fresh(0); phrase(); note(&trk[1], 0, 33, 7); keep(); key(white(2)); run_ms(100); turn(EN_K3, 1); ok = aw.bank && answer_room() == 1u; press(B_OCTUP); frame();
    ok &= bank_stored(1) && !bank_fetch(1, &q) && !memcmp(q.step[0], aw.step, 16u * sizeof(step_t)) && !memcmp(q.step[1], kept[1], sizeof kept[1]) && same();
    bad += check("ANSWER: to the next empty pattern: the answer in the phrase's place, the other tracks as they are; the live steps untouched", ok);
    key(white(0)); press(B_OCTUP); frame(); ok = bank_stored(2); hold(B_SAVE); ok &= !bank_stored(2) && bank_stored(1) && same();
    bad += check("ANSWER: the next goes to the next; SAVE held takes just that one back", ok);
    seq_start(); key(white(0)); run_ms(300); press(B_OCTUP); ok = !bank_stored(2) && same(); seq_stop();
    for (i = 1; i < PB_N; i++) if (!bank_stored(i)) bank_write(i, &q);
    key(white(0)); press(B_OCTUP); ok &= same() && answer_room() == PB_N; bank_write(5, 0); ok &= answer_room() == 5u; turn(EN_K3, -1); ok &= !aw.bank;
    bad += check("ANSWER: playing: it says stop first; all 64 full: nothing overwritten", ok);

    /* ---- played ---- */
    fresh(0); phrase(); note(&trk[1], 0, 33, 0); seq_start(); run_ms(100); key(white(0)); { uint32_t last = 99, top = 0, two = 0, bars = 0; ok = 1;
      for (i = 0; i < 12000u; i++) { render(32); if (trk[0].seq_idx != last) { if (last != 99u) ok &= trk[0].seq_idx == (last + 1u) % 32u || (last < 16u && trk[0].seq_idx == (last + 1u) % 16u); last = trk[0].seq_idx; if (last > top) top = last; if (last == 0u) bars++; two += (trk[1].seq_idx & 15u) == (last & 15u); n++; } }
      bad += check("ANSWER: playing: the phrase, then the answer, step after step; the other tracks in time", ok && top == 31u && bars >= 2u && trk[0].seq_idx % 16u == trk[1].seq_idx); }
    go_title("CLOCK"); run_ms(6000); ok = !an.live && trk[0].seq_idx < 16u && trk[0].seq_idx == trk[1].seq_idx; seq_stop(); render(CTL * 4u);
    bad += check("ANSWER: .. the page left: the phrase alone again, still in time; stopped, no note held", ok && !held());
    /* kept while it plays: the same sound as if it only went on being heard */
    { static uint32_t *R; R = mmap(0, 64, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
      fresh(1); phrase(); key(white(2)); run_ms(5000); rng_state = 5; seq_start(); run_ms(3000);
      for (k = 0; k < 2u; k++) { fflush(stdout); if (!fork()) { hsum = 0; if (k) press(B_OCTUP); else { btn_down(B_SEQ); btn_up(B_SEQ); host_pressed = 0; frame(); frame(); } go_title("ANSWER"); render(FS * 8u); R[k] = hsum; R[2] = trk[0].p[P_SLEN]; _exit(0); } wait(0); }
      bad += check("ANSWER: kept while playing: every sample as if it were still only heard", R[0] && R[0] == R[1] && R[2] == 32u); }
    fresh(0); phrase(); key(white(4)); render(CTL * 4u); ok = an.solo == 1u && held(); run_ms(6000); ok &= !an.solo && !held() && !song.playing;
    bad += check("ANSWER: stopped: the answer alone, once, and it ends", ok);
    song.g[G_CLOCK] = 1; run_ms(64); key(white(4)); run_ms(300); ok = an.solo == 1u; run_ms(6000); ok &= !an.solo && !held(); song.g[G_CLOCK] = 0; run_ms(64);
    bad += check("ANSWER: .. with an external clock that is not running too", ok);
    song.rec = 1; seq_start(); key(white(0)); ok = !aw.have; song.rec = 0; key(white(0)); run_ms(64); ok &= aw.have; song.rec = 1; frame(); ok &= !aw.have && !an.live; song.rec = 0; seq_stop();
    bad += check("ANSWER: not while recording", ok);

    /* ---- the ORACLE's, EVOL, HAUNT ---- */
    fresh(0); memset(&ora, 0, sizeof ora); go_title("ORACLE"); frame(); { ora_read_t w = {10, 0, 0, 12345u}; ora_apply(&w); } run_ms(300); ok = song.g[G_DREAM] == 1; seq_stop(); transport_req = 0;
    for (i = 0; i < NTRK; i++) { song.sel = (uint8_t)i; go_title("ANSWER"); frame(); keep(); if (!an_phrase()) continue; for (k = 2; k < 6u; k++) { key(white(k)); ok &= aw.have && ties_ok(aw.step, aw.p) && same(); } }
    song.sel = 0; frame(); key(white(2)); press(B_OCTUP); ok &= ui.confirm == CF_ANSWER; press(B_OCTUP); frame(); ok &= !ui.confirm && song.g[G_DREAM] == 0 && ora_theirs() && !haunt_count();
    bad += check("ANSWER: on the ORACLE's piece: every track answers; kept after a question, EVOL off, the ORACLE will ask before it writes over it", ok);
    song.g[G_DREAM] = 1; project_capture(&a); keep(); project_restore_runtime(&a); frame(); seq_start(); run_ms(30000); seq_stop();
    bad += check("a project saved with EVOL on: loads with it off, its notes as saved after 30 s of playing", a.g[G_DREAM] == 1 && song.g[G_DREAM] == 0 && same());

    /* ---- anything, in any order ---- */
    { uint32_t stuck = 0, wrote = 0, e; peak = 0;
      static const uint8_t ENG[5] = {0, 5, 11, ENGI_DRUM, 14};
      for (e = 0; e < 5u; e++) { fresh(ENG[e]); trk[0].p[P_VOICE] = (int16_t)(e % 4u); phrase(); note(&trk[1], 0, 40, 15); keep();
        for (i = 0; i < 1500u; i++) { uint32_t r = rng() % 100u; int ann = 0;
          if (r < 45u) key(white(rng() % 10u)); else if (r < 55u) transport_req = song.playing ? 2 : 1; else if (r < 62u) go_title(rng() % 2u ? "CLOCK" : "SCL");
          else if (r < 80u) go_title("ANSWER"); else if (r < 84u) { song.sel = (uint8_t)(rng() % 2u); } else if (r < 88u) turn(EN_K1, rng() % 2u ? 1 : -1);
          else if (r < 92u) { ann = 1; aw.bank = 0; go_title("ANSWER"); press(B_OCTUP); if (ui.confirm) press(rng() % 2u ? B_OCTUP : B_OCTDN); } else if (r < 94u) hold(B_SAVE);
          (void)ann; run_ms(16u + rng() % 300u);
          wrote += memcmp(kept[0], trk[0].step, 4u * sizeof(step_t)) != 0;
          if (rng() % 12u == 0u) { seq_stop(); transport_req = 0; answer_end(); run_ms(48); stuck += held(); } }
        seq_stop(); answer_end(); run_ms(64); stuck += held(); for (i = 0; i < NTRK; i++) if (!ties_ok(trk[i].step, NSTEP)) wrote += 1000u; }
      printf("        (7500 random moves on 5 engines: %u notes stuck, the phrase changed %u times, peak %d)\n", stuck, wrote, peak);
      bad += check("ANSWER: 7500 random moves: no stuck note, the phrase's start never changed, ties whole, no broken sample", !stuck && !wrote && peak <= 32768); }

    if (dir) { char f[512]; snprintf(f, sizeof f, "%s/answers.wav", dir); wf = fopen(f, "wb"); wav_hdr(wf, FS * 200u);
      fresh(ENGI_SAMPLE); apply_preset_to(&trk[0], 10); trk[0].p[P_SDIV] = 1; song.g[G_BPM] = 100; phrase(); trk[0].p[P_SCALE] = 2; trk[0].p[P_ROOT] = 2; run_ms(100);
      for (k = 0; k < 6u; k++) { go_title("ANSWER"); frame(); seq_start(); key(white(k)); run_ms(9500); seq_stop(); answer_end(); run_ms(1200); } fclose(wf); wf = 0; }
    puts(bad ? "ANSWER TEST FAILED" : "answer tests passed");
    return bad != 0;
}
