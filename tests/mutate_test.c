/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.3 through the UI's and the sequencer's own code: HOME > MUTATE (mutate.c, mutate_ui.c), and a pattern held until
 * STOP (hold.c) */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FLASH 1
#define UI_TEST_FLASH "banks_flash.h"
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ui_test.c"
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
static void note(uint32_t t, uint32_t i, uint32_t n, uint32_t ties)
{
    step_t *s = &trk[t].step[i]; memset(s, 0, sizeof *s); s->time = ST_NOTE; s->n = 1; s->note[0] = (uint8_t)n; s->vel = 96;
    while (ties--) { ++s; memset(s, 0, sizeof *s); s->time = ST_TIE; }
}
static void fresh(void)
{
    uint32_t i;
    mutate_end(); ui_power_on(); hn.amt = 0; song.master_q12 = 4096; song.sel = 0;
    for (i = 0; i < NTRK; i++) { trk[i].eng_req = 0; apply_preset_to(&trk[i], 0); track_defaults_steps(&trk[i]); trk[i].p[P_SLEN] = 16; trk[i].p[P_SDIV] = 2; trk[i].p[P_VOICE] = V_POLY; }
    bank_forget(); kept_idea.to = 0; undo.trk = 0; memset(&mw, 0, sizeof mw); mw.swaps = pb.swaps; kept_idea.id = kept_idea.undo = 0; go_title("MUTATE"); run_ms(64);
}
static void tune(void) { note(0, 0, 50, 3); note(0, 4, 53, 0); trk[0].step[4].flags = SF_ACCENT; note(0, 6, 57, 1); note(0, 10, 56, 0); note(0, 12, 50, 3); note(1, 0, 38, 7); note(1, 8, 41, 7); note(2, 0, 62, 0); note(2, 8, 65, 0); }
static step_t kept[NTRK][NSTEP]; static int16_t kp[NTRK][P_COUNT]; static motion_store_t km;
static void keep(void) { uint32_t i; for (i = 0; i < NTRK; i++) { memcpy(kept[i], trk[i].step, sizeof kept[i]); memcpy(kp[i], trk[i].p, sizeof kp[i]); } km = motion; }
static int same(void) { uint32_t i; for (i = 0; i < NTRK; i++) if (memcmp(kept[i], trk[i].step, sizeof kept[i]) || memcmp(&kp[i][P_SLEN], &trk[i].p[P_SLEN], 8)) return 0; return !memcmp(&km, &motion, sizeof km); }
static int ties_ok(const step_t *d, uint32_t len) { uint32_t i; for (i = 0; i < len; i++) { const step_t *w = &d[(i + len - 1u) % len]; if (d[i].time == ST_TIE && !mu_note(w) && w->time != ST_TIE) return 0; } return 1; }
static uint32_t held(void) { uint32_t i, j, n = 0; for (i = 0; i < NTRK; i++) for (j = 0; j < NVOICE; j++) n += trk[i].v[j].gate && trk[i].v[j].active; return n; }
static uint32_t differ(const step_t *a, const step_t *b, uint32_t n) { uint32_t i, k = 0; for (i = 0; i < n; i++) k += memcmp(&a[i], &b[i], sizeof *a) != 0; return k; }
#define HEARD(t) mu_buf[mw.cur][t]

/* the same music: a rest's or a tie's left-over note bytes are not kept in flash, and not heard */
static int same_music(const step_t *a, const step_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) if (a[i].time != b[i].time || (a[i].time == ST_NOTE && memcmp(&a[i], &b[i], sizeof *a))) return 0; return 1; }

int main(void)
{
    int bad = 0, ok; uint32_t i, j, k, n;
    static project_t a, b; static chain_pattern_t q; static step_t w[NTRK][NSTEP], x[NTRK][NSTEP];
    BANKS_FLASH(); ui_power_on(); bank_boot();

    fresh(); ok = str_eq(cur_page()->title, "MUTATE") && song.grid == 5u; keep(); n = held(); for (i = 0; i < 27u; i++) key(i); render(CTL * 4u);
    bad += check("MUTATE: its keys are silent; no notes: it says so, nothing happens", ok && same() && !mw.have && !mu.on && held() == n && !song.playing);

    /* ---- nothing written ---- */
    tune(); keep(); project_capture(&a); ok = 1;
    for (i = 0; i < 30u; i++) { key(white(i % 4u)); run_ms(100); ok &= same() && mw.have; }
    seq_start(); for (i = 0; i < 60u; i++) { if (i % 9u == 8u) turn(EN_K2, i & 1u ? 1 : -1); key(white(i % 5u)); run_ms(500); ok &= same(); } seq_stop();
    project_capture(&b); bad += check("MUTATE: 90 key presses, stopped and playing: steps, automation and the project as before, byte for byte", ok && !memcmp(&a, &b, sizeof a));

    /* ---- what a variation is ---- */
    { uint32_t f[8] = {0}, amt, seen = 0; double ch[4] = {0}, cn[4] = {0}; static step_t d[NSTEP];
      fresh();
      for (n = 0; n < 40000u; n++) {
        track_t *t = &trk[0]; uint32_t len = 1u + rng() % NSTEP, at = rng() % 3u, set = 0, n0, acc = 0;
        amt = 1u + rng() % 100u; track_defaults_steps(t); t->p[P_SLEN] = (int16_t)len;
        while (at < len) { uint32_t tie = rng() % 4u; if (at + tie >= len) tie = len - 1u - at; note(0, at, 40u + rng() % 40u, tie);
            if (!(rng() % 5u)) { t->step[at].n = 3; t->step[at].note[1] = (uint8_t)(t->step[at].note[0] + 3u); t->step[at].note[2] = (uint8_t)(t->step[at].note[0] + 7u); }
            if (!(rng() % 5u)) t->step[at].flags = SF_ACCENT; if (!(rng() % 6u)) step_set_ratchet(&t->step[at], 3); if (!(rng() % 6u)) t->step[at].flags |= SF_SLIDE;
            at += tie + 1u + rng() % 4u; }
        if (len > 2u && !(rng() % 4u) && t->step[0].time == ST_REST && mu_note(&t->step[len - 1u])) t->step[0].time = ST_TIE;
        n0 = mu_count(t->step, len); if (!n0) continue;
        for (i = 0; i < len; i++) if (mu_note(&t->step[i])) for (j = 0; j < t->step[i].n; j++) set |= 1u << t->step[i].note[j] % 12u;
        memcpy(kept[0], t->step, sizeof kept[0]); mutate_make(d, t, amt); seen++;
        f[0] += memcmp(kept[0], t->step, sizeof kept[0]) != 0; f[1] += !ties_ok(d, len); f[2] += !mu_count(d, len);
        for (i = 0; i < len; i++) if (mu_note(&d[i])) for (j = 0; j < d[i].n; j++) f[3] += !(set >> d[i].note[j] % 12u & 1u);
        for (i = len; i < NSTEP; i++) f[4] += memcmp(&d[i], &t->step[i], sizeof *d) != 0;
        for (i = 0; i < len; i++) { acc = mu_note(&t->step[i]) && (!i || (t->step[i].flags & SF_ACCENT)); if (acc && amt < 40u) f[5] += !mu_note(&d[i]) || memcmp(d[i].note, t->step[i].note, 4) || (t->step[i].flags & SF_ACCENT && !(d[i].flags & SF_ACCENT)); 
            f[6] += d[i].n > 4u || d[i].time > ST_REST || d[i].vel > 127u; }
        f[7] += mu_count(d, len) > n0 * 2u + 2u;
        if (n0 >= 6u) { ch[(amt - 1u) / 25u] += (double)differ(d, t->step, len) / n0; cn[(amt - 1u) / 25u]++; }
      }
      for (i = 0; i < 4u; i++) ch[i] /= cn[i];
      printf("        (%u sequences; faults: written %u, ties %u, empty %u, new pitch %u, past LEN %u, first/ACC lost %u, bad step %u, crowded %u)\n", seen, f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7]);
      printf("        (steps changed for each note, AMOUNT 1-25: %.2f, 26-50: %.2f, 51-75: %.2f, 76-100: %.2f)\n", ch[0], ch[1], ch[2], ch[3]);
      for (i = 0, ok = 1; i < 8u; i++) ok &= !f[i];
      bad += check("MUTATE: 40000 sequences: own steps untouched, ties whole, never empty, no new pitch, first and ACC steps safe low", ok);
      bad += check("MUTATE: AMOUNT: the more, the more changes; low is a little", ch[0] < ch[1] && ch[1] < ch[2] && ch[2] < ch[3] && ch[0] < 0.45 && ch[3] > 0.8); }

    /* ---- the keys ---- */
    fresh(); tune(); keep(); ok = 1; key(white(0)); memcpy(w, mu_buf[mw.cur], sizeof w);
    for (i = 0; i < 60u; i++) { key(white(0)); memcpy(x, mu_buf[mw.cur], sizeof x); ok &= memcmp(x[0], w[0], sizeof w[0]) && memcmp(x[0], trk[0].step, sizeof x[0]) && mw.prev && !memcmp(mu_buf[mw.prev - 1u], w, sizeof w); memcpy(w, x, sizeof w); }
    bad += check("MUTATE: key 1, 60 times: never the own steps, never the same twice running", ok);
    key(white(0)); memcpy(x, mu_buf[mw.cur], sizeof x); key(white(1)); ok = !memcmp(mu_buf[mw.cur], w, sizeof w) && mu.play == mw.cur && mu.on == 1u; key(white(1)); ok &= !memcmp(mu_buf[mw.cur], x, sizeof x);
    bad += check("MUTATE: key 2: the one before; again: the later one", ok);
    key(white(2)); ok = mw.mine && !mu.on && mw.have; press(B_OCTUP); ok &= same() && mw.have; key(white(2)); ok &= !mw.mine && mu.on == 1u && !memcmp(mu_buf[mw.cur], x, sizeof x); key(white(2)); key(white(0)); ok &= !mw.mine && mu.on;
    bad += check("MUTATE: key 3: the own steps, again the variation; OCT+ on the own steps keeps nothing", ok);
    fresh(); tune(); keep(); key(white(1)); key(white(2)); ok = !mw.have && !mu.on; key(white(0)); key(white(1)); ok &= mw.have && !mw.prev; press(B_OCTDN); ok &= !mw.have && !mu.on && same() && mutate_on();
    bad += check("MUTATE: keys 2 and 3 with nothing there do nothing; OCT- lets a variation go", ok);

    /* ---- heard ---- */
    fresh(); tune(); for (i = 0; i < 16u; i++) { step_clear(&trk[0].step[i]); } note(0, 0, 50, 0); note(0, 8, 53, 0); keep(); seq_start(); run_ms(300);
    { uint32_t miss = 0, last = 99, hits = 0; const step_t *s;
      for (k = 0; k < 25u; k++) { key(white(k % 3u == 2u ? 2 : 0)); for (i = 0; i < 1000u; i++) { render(32); if (trk[0].seq_idx != last) { last = trk[0].seq_idx; s = mu.on ? &HEARD(0)[last] : &trk[0].step[last]; if (mu_note(s)) { uint32_t v; hits++; for (v = 0; v < NVOICE && !(trk[0].v[v].active && trk[0].v[v].note == s->note[0]); v++) ; miss += v == NVOICE; } } } }
      bad += check("MUTATE: playing: what the page shows is what sounds, changed at any moment", !miss && hits > 15u && same()); if (miss || hits <= 15u) printf("  miss %u hits %u\n", miss, hits); }
    ok = trk[0].seq_idx == trk[1].seq_idx; go_title("CLOCK"); run_ms(3000); ok &= !mu.on && !mw.have && trk[0].seq_idx == trk[1].seq_idx; seq_stop(); render(CTL * 4u);
    bad += check("MUTATE: .. the page left: the own steps, still in time; stopped, no note held", ok && !held() && same());

    /* ---- kept here ---- */
    fresh(); tune(); motion.count = 0; { motion_event_t e = {(uint8_t)(0 << 6 | 6), MOTION_LOCK | P_PAN, 20}; motion.event[motion.count++] = e; e.place = 1u << 6 | 9u; motion.event[motion.count++] = e; motion.on = 15; } keep(); seq_start(); run_ms(200);
    turn(EN_K1, 90); ok = mutate_amt() == 100u; do key(white(0)); while (HEARD(0)[6].time != ST_REST); memcpy(w[0], HEARD(0), sizeof w[0]); press(B_OCTUP);
    ok &= !mw.have && !mu.on && !memcmp(trk[0].step, w[0], sizeof w[0]) && !memcmp(trk[1].step, kept[1], sizeof kept[1]) && !memcmp(trk[2].step, kept[2], sizeof kept[2]) && motion.count == 1u && motion.event[0].place == (1u << 6 | 9u) && trk[0].p[P_SLEN] == 16 && song.playing;
    bad += check("MUTATE: OCT+ HERE while playing: the variation is the track's own; the others, LEN and their locks stay; an empty step's lock goes", ok);
    hold(B_SAVE); ok = same(); hold(B_SAVE); ok &= !memcmp(trk[0].step, w[0], sizeof w[0]) && motion.count == 1u; hold(B_SAVE); ok &= same();
    bad += check("MUTATE: SAVE held: all of it back, the locks too; again: forth", ok);
    for (k = 0; k < 4u; k++) { key(white(0)); press(B_OCTUP); } ok = !same() && mw.kept; memcpy(w[0], trk[0].step, sizeof w[0]); key(white(0)); press(B_OCTDN); ok &= !mw.have && !memcmp(trk[0].step, w[0], sizeof w[0]); press(B_OCTDN); ok &= same();
    hold(B_SAVE); ok &= !memcmp(trk[0].step, w[0], sizeof w[0]); press(B_OCTDN); ok &= same(); press(B_OCTDN); ok &= same();
    bad += check("MUTATE: four kept, one on the other: OCT- drops the one heard, OCT- again: the original; SAVE held undoes that too", ok);
    key(white(0)); press(B_OCTUP); go_title("CLOCK"); frame(); go_title("MUTATE"); frame(); press(B_OCTDN); ok = same(); seq_stop();
    key(white(0)); press(B_OCTUP); go_title("ENV"); frame(); hold(B_SAVE); ok &= same();
    bad += check("MUTATE: the original is still there after another page; SAVE held works from there", ok);
    fresh(); tune(); keep(); turn(EN_K2, 1); key(white(0)); ok = mw.all && mw.mask == 7u && mu.on == 7u; for (i = 0; i < 3u; i++) ok &= memcmp(HEARD(i), trk[i].step, sizeof trk[i].step) != 0; memcpy(w, mu_buf[mw.cur], sizeof w); press(B_OCTUP);
    for (i = 0; i < NTRK; i++) ok &= !memcmp(trk[i].step, w[i], sizeof w[i]); hold(B_SAVE); ok &= same();
    bad += check("MUTATE: ALL: every track with notes (not the empty one); kept and taken back together", ok);
    fresh(); tune(); keep(); key(white(0)); track_select(1); frame(); ok = !mw.have && !mu.on && same(); song.sel = 0; frame(); key(white(0)); song.rec = 1; seq_start(); frame(); ok &= !mw.have && !mu.on; key(white(0)); ok &= !mw.have; song.rec = 0; seq_stop();
    set_engine_of(&trk[0], ENGI_DRUM); run_ms(100); trk[0].step[0].hit = 1; key(white(0)); ok &= !mw.have;
    bad += check("MUTATE: another track, recording: the variation goes; not for a drum track", ok);

    /* ---- the next pattern ---- */
    fresh(); tune(); keep(); key(white(0)); memcpy(w[0], HEARD(0), sizeof w[0]); turn(EN_K3, 1); ok = mw.bank && hold_room() == 0u; press(B_OCTUP); frame();
    ok &= bank_stored(0) && !bank_fetch(0, &q) && same_music(q.step[0], w[0], NSTEP) && !memcmp(q.step[1], kept[1], sizeof kept[1]) && !memcmp(q.timing[0], &trk[0].p[P_SLEN], 8) && same() && mw.have;
    bad += check("MUTATE: TO the next empty pattern, stopped: the whole pattern with the variation there; the live steps untouched", ok);
    hold(B_SAVE); ok = !bank_stored(0) && same(); bad += check("MUTATE: SAVE held: that pattern is empty again", ok);
    press(B_OCTUP); frame(); seq_start(); run_ms(200); key(white(0)); memcpy(w[0], HEARD(0), sizeof w[0]); press(B_OCTUP); run_ms(4000); ok = kept_idea.id == 2u && !bank_stored(1) && song.playing && same();
    key(white(0)); memcpy(x[0], HEARD(0), sizeof x[0]); press(B_OCTUP); ok &= ui.confirm == CF_HOLD; press(B_OCTDN); ok &= !ui.confirm && kept_idea.id == 2u && !memcmp(kept_idea.q.step[0], w[0], sizeof w[0]);
    bad += check("MUTATE: playing: held (B02's turn: A02); a second one asks, OCT- keeps the first", ok);
    ok = ui.act == 4u; press(B_OCTUP); press(B_OCTUP); ok &= ui.act == 4u && !ui.confirm && kept_idea.id == 2u && !memcmp(kept_idea.q.step[0], x[0], sizeof x[0]); go_title("SCL"); transport_req = 2; run_ms(500); ok &= !bank_stored(1); run_ms(5000);
    ok &= !kept_idea.id && bank_stored(1) && !bank_fetch(1, &q) && same_music(q.step[0], x[0], NSTEP) && same();
    bad += check("MUTATE: .. OCT+ takes the second; written after STOP, on another page", ok);
    go_title("MUTATE"); seq_start(); run_ms(100); key(white(0)); press(B_OCTUP); ok = kept_idea.id == 3u; seq_stop(); run_ms(300); seq_start(); run_ms(3000); ok &= kept_idea.id == 3u && !bank_stored(2); hold(B_SAVE); ok &= !kept_idea.id; seq_stop(); run_ms(6000); ok &= !bank_stored(2);
    bad += check("MUTATE: PLAY again at once: still held; SAVE held lets it go, nothing written", ok);
    for (i = 0; i < PB_N; i++) if (!bank_stored(i)) bank_write(i, &q);
    { static uint8_t f0[4096]; uint32_t s = bank_pair_read(5); memcpy(f0, st_buf, s < sizeof f0 ? s : sizeof f0); go_title("MUTATE"); key(white(0)); press(B_OCTUP); seq_start(); run_ms(100); press(B_OCTUP); ok = !kept_idea.id && !ui.confirm; seq_stop(); run_ms(5000); (void)bank_pair_read(5); ok &= !memcmp(f0, st_buf, s < sizeof f0 ? s : sizeof f0) && same(); }
    bad += check("MUTATE: all 64 full: it says so, nothing overwritten", ok);
    for (i = 0; i < PB_N; i++) bank_write(i, 0);

    /* ---- KNOB 3: every empty pattern can be picked, none with something in it ---- */
    { uint32_t was, seen = 0; fresh(); tune(); keep(); for (i = 0; i < PB_N; i++) if (bank_stored(i)) bank_write(i, 0);
      pb_capture(&q); bank_write(2, &q); bank_write(3, &q); bank_write(63, &q); ok = !mw.bank; turn(EN_K3, -1); ok &= !mw.bank;
      for (i = 0, was = 0; i < 61u; i++) { turn(EN_K3, 1); ok &= mw.bank && !bank_stored(hold_room()) && (!i || hold_room() > was); was = hold_room(); seen++; } ok &= was == 62u; turn(EN_K3, 1); turn(EN_K3, 5); ok &= hold_room() == 62u;
      for (i = 0; i < 60u; i++) turn(EN_K3, -1); ok &= mw.bank && !hold_room(); turn(EN_K3, -1); ok &= !mw.bank; turn(EN_K3, 1); ok &= mw.bank && !hold_room(); turn(EN_K3, 2); ok &= hold_room() == 4u;
      bad += check("MUTATE: KNOB 3: HERE, then all 61 empty patterns one by one, past the 3 in use, and back", ok);
      key(white(0)); memcpy(w[0], HEARD(0), sizeof w[0]); press(B_OCTUP); frame(); ok = bank_stored(4) && !bank_stored(0) && !bank_stored(1) && !bank_fetch(4, &q) && same_music(q.step[0], w[0], NSTEP) && hold_room() == 5u && same();
      bad += check("MUTATE: .. A05 picked: saved there, A01 stays empty; the next one offered is A06", ok);
      seq_start(); run_ms(100); turn(EN_K3, 3); ok = hold_room() == 8u; key(white(0)); press(B_OCTUP); ok &= kept_idea.id == 9u; turn(EN_K3, 2); key(white(0)); memcpy(x[0], HEARD(0), sizeof x[0]); press(B_OCTUP); ok &= ui.confirm == CF_HOLD; press(B_OCTUP); ok &= kept_idea.id == 11u; seq_stop(); run_ms(6000);
      ok &= bank_stored(10) && !bank_stored(8) && !bank_fetch(10, &q) && same_music(q.step[0], x[0], NSTEP) && same();
      bad += check("MUTATE: .. picked while playing: held for that one, saved there after STOP", ok);
      for (i = 0; i < PB_N; i++) if (bank_stored(i)) bank_write(i, 0); }

    /* ---- the drawing: 16 steps across the panel, 17 and more, 64: on the panel, whole ---- */
    { static const uint8_t L[6] = {1, 8, 16, 17, 32, 64}; fresh(); tune(); ok = 1;
      for (i = 0; i < 6u; i++) for (j = 0; j < 2u; j++) { trk[0].p[P_SLEN] = L[i]; turn(EN_K2, j ? 1 : -1); key(white(0)); ui.msg_t = 0; ui.force = 1; for (k = 0; k < 8u; k++) ui_draw();
        ok &= mw.have; }
      bad += check("MUTATE: drawn at LEN 1 to 64, one track and ALL", ok); }

    /* ---- other music ---- */
    fresh(); tune(); key(white(0)); press(B_OCTUP); ok = mw.kept; key(white(0)); bank_write(9, &q); seq_start(); run_ms(100); bank_go(9, PB_AT_STEP); run_ms(500); keep(); ok &= !mu.on && !mw.have && !mw.kept && pb.cur == 9u; press(B_OCTDN); ok &= same(); hold(B_SAVE); ok &= same(); seq_stop(); bank_write(9, 0);
    bad += check("MUTATE: another pattern: the variation goes, and nothing of the old one comes back into it", ok);
    fresh(); tune(); keep(); key(white(0)); press(B_OCTUP); key(white(0)); gb_scene_load(3); go_title("MUTATE"); frame(); keep(); ok = 1; ok &= !mw.have && !mu.on && !mw.kept && same(); press(B_OCTDN); ok &= same();
    bad += check("MUTATE: other steps loaded (as a project is): the same", ok);

    /* ---- HAND, HAUNT and CLOCK OUT along with it ---- */
    fresh(); tune(); keep(); hn.amt = 100; song.g[G_HAND] = 127; seq_start(); for (i = 0; i < 40u; i++) { key(white(0)); run_ms(300); } ok = same() && !haunt_count(); press(B_OCTUP); frame(); run_ms(200); ok &= !haunt_count(); hold(B_SAVE); run_ms(200); ok &= same() && !haunt_count(); seq_stop(); render(CTL * 4u); hn.amt = 0;
    bad += check("MUTATE with HAND and HAUNT up: neither a variation nor a keep leaves ghosts; nothing changed", ok && !held());

    /* ---- anything, in any order ---- */
    { uint32_t stuck = 0, wrote = 0, e; peak = 0;
      static const uint8_t ENG[5] = {0, 5, 11, 14, 16};
      for (e = 0; e < 5u; e++) { fresh(); trk[0].eng_req = ENG[e]; apply_preset_to(&trk[0], 0); trk[0].p[P_VOICE] = (int16_t)(e % 4u); tune(); song.g[G_HAND] = (int16_t)(e * 30u); keep();
        for (i = 0; i < 1500u; i++) { uint32_t r = rng() % 100u;
          if (r < 45u) key(white(rng() % 4u)); else if (r < 55u) transport_req = song.playing ? 2 : 1; else if (r < 60u) go_title(rng() % 2u ? "CLOCK" : "ANSWER");
          else if (r < 78u) go_title("MUTATE"); else if (r < 82u) song.sel = (uint8_t)(rng() % 3u); else if (r < 86u) turn(EN_K1 , rng() % 2u ? 9 : -9);
          else if (r < 90u) turn(EN_K2, rng() % 2u ? 1 : -1); else if (r < 95u) { press(B_OCTUP); if (ui.confirm) press(rng() % 2u ? B_OCTUP : B_OCTDN); } else if (r < 97u) hold(B_SAVE); else press(B_OCTDN);
          run_ms(16u + rng() % 300u);
          for (j = 0; j < NTRK; j++) wrote += !ties_ok(trk[j].step, mu_len(&trk[j])) || (j < 3u && !mu_count(trk[j].step, 16));
          if (rng() % 12u == 0u) { seq_stop(); transport_req = 0; answer_end(); mutate_end(); run_ms(48); stuck += held(); } }
        seq_stop(); answer_end(); mutate_end(); run_ms(64); stuck += held(); for (i = 0; i < PB_N; i++) if (bank_stored(i)) bank_write(i, 0); }
      printf("        (7500 random moves on 5 engines: %u notes stuck, %u broken steps, peak %d)\n", stuck, wrote, peak);
      bad += check("MUTATE: 7500 random moves: no stuck note, ties whole, never empty, no broken sample", !stuck && !wrote && peak <= 32768); }
    puts(bad ? "MUTATE TEST FAILED" : "mutate tests passed");
    return bad != 0;
}
