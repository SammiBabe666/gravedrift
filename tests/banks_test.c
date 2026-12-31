/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* PATTERN BANKS (banks.c, bank_store.c, bank_ui.c): save, switch at the loop's end, program changes, the unsaved work
 * kept, all 64 at their fullest, a power cut at every write, the wear over the spare sectors */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FLASH 1
#define UI_TEST_FLASH "banks_flash.h"
#include <stdlib.h>
#include "ui_test.c"
/* the editor's backup over the same flash (editor_backup.c), a pair of patterns an object */
enum { ED_BACKUP_LIST = 65, ED_BACKUP_GET, ED_BACKUP_PUT };
static uint8_t rep[1024], ed_smp_buf[512] __attribute__((aligned(4)));
static uint32_t rep_n;
static void ed_b(uint32_t v) { if (rep_n < sizeof rep) rep[rep_n++] = (uint8_t)(v & 127u); }
static uint32_t ed_unpack7(const uint8_t *a, uint32_t na, uint8_t *out, uint32_t max)
{
    uint32_t n = 0, j, m, k;
    while (na && n < max) {
        m = *a++; na--; k = na > 7u ? 7u : na;
        if (!k || n + k > max || (m >> k)) return 0;
        for (j = 0; j < k; j++, na--) out[n++] = (uint8_t)(*a++ | ((m >> j) & 1u) << 7);
    }
    return na ? 0u : n;
}
static int ed_flash_stop(void) { return transport_busy(); }
#define fm1_wdt_feed() ((void)0)
#include "../firmware/src/editor_backup.c"
static uint32_t ask(uint32_t cmd, const uint8_t *a, uint32_t n) { rep_n = 0; ed_backup_handle(cmd, a, n); return rep_n; }
static void w32(uint8_t *a, uint32_t v) { uint32_t i; for (i = 0; i < 5u; i++) a[i] = (uint8_t)(v >> (7u * i) & (i == 4u ? 15u : 127u)); }
static uint32_t put_pair(uint32_t p, const uint8_t *b, uint32_t len)   /* the rc of the first step that fails, else commit's */
{
    uint8_t a[300]; uint32_t off, i, j, n;
    a[0] = 0; a[1] = (uint8_t)(64u + p); w32(a + 2, len); w32(a + 7, st_crc32(b, len));
    ask(ED_BACKUP_PUT, a, 12); if (rep[2]) return rep[2];
    for (off = 0; off < len; off += 256u) {
        a[0] = 1; w32(a + 2, off); n = 7;
        for (i = 0; i < 256u; i += 7u) { uint32_t m = 0, k = 256u - i < 7u ? 256u - i : 7u; for (j = 0; j < k; j++) m |= (uint32_t)(b[off + i + j] >> 7) << j; a[n++] = (uint8_t)m; for (j = 0; j < k; j++) a[n++] = b[off + i + j] & 127u; }
        ask(ED_BACKUP_PUT, a, n); if (rep[2]) return rep[2];
    }
    a[0] = 2; ask(ED_BACKUP_PUT, a, 2); return rep[2];
}
static void render(uint32_t n)
{
    int32_t o[2 * CTL];
    while (n) { uint32_t k = n < CTL ? n : CTL; mix_block(o, k); n -= k; }
}
static void run_ms(uint32_t ms) { uint32_t i; for (i = 0; i < ms / 16u; i++) { frame(); render(FS * 16u / 1000u); } }
static uint32_t blk(uint32_t p) { uint32_t k; for (k = 0; k < 27u; k++) if (key_black(k) && key_place(k) == p) return k; return 0; }
static void key(uint32_t k) { key_down(k); frame(); key_up(k); frame(); }
static void fill(uint32_t note, uint32_t len)          /* a pattern to know again: one note a step on every track */
{
    uint32_t t, i;
    motion.count = 0;
    for (t = 0; t < NTRK; t++) {
        for (i = 0; i < NSTEP; i++) step_clear(&trk[t].step[i]);
        for (i = 0; i < len; i++) { trk[t].step[i].n = 1; trk[t].step[i].note[0] = (uint8_t)(note + t); trk[t].step[i].time = ST_NOTE; trk[t].step[i].vel = 100; }
        trk[t].p[P_SLEN] = (int16_t)len; trk[t].p[P_SDIV] = 2;
    }
}
static int is(uint32_t note, uint32_t len) { uint32_t t; for (t = 0; t < NTRK; t++) if (trk[t].step[0].note[0] != note + t || trk[t].p[P_SLEN] != (int)len) return 0; return 1; }
static void octup(void) { press(B_OCTUP); frame(); }      /* (the tap acts as it is let go: a pass more) */
static void octdn(void) { press(B_OCTDN); frame(); }
static int blank(void) { uint32_t i; for (i = 0; i < NTRK; i++) if (!seq_is_empty(&trk[i])) return 0; return !motion.count; }
static int holds(uint32_t id, uint32_t note) { static chain_pattern_t h; return !bank_fetch(id, &h) && h.step[0][0].note[0] == note; }
/* 4.4.1: every white key loads, an empty pattern blank; stopped with steps not saved it asks first */
static int press_test(void)
{
    int bad = 0, ok; uint32_t i, n, k, sw;
    static chain_pattern_t q;
    BANKS_FLASH(); ui_power_on(); gb_scene_load(0); bank_boot(); bank_forget(); pb.kept = 0; bk_sel = 0; go_title("BANKS");
    n = bk_seq; key(white(4));
    bad += check("4.4.1 nothing written yet: an empty pattern opens, no question", !ui.confirm && pb.cur == 4 && blank() && bk_seq == n);
    fill(41, 16); run_ms(400); ui.act = 4; octup(); bad += check("  OCT+ saves right there, no question", !ui.confirm && holds(4, 41) && pb.cur == 4);
    key(white(7)); bad += check("saved: an empty one opens blank at once, no question", !ui.confirm && blank() && pb.cur == 7 && !pb.kept && holds(4, 41));
    trk[0].p[P_SLEN] = 32; ui.home = 1; ui.force = 1; frame(); bad += check("  HOME is empty", ui.home && blank()); go_title("BANKS");
    key(white(4)); bad += check("  back: the saved one is as it was", is(41, 16) && !ui.confirm);
    key(white(7)); fill(42, 16); key(white(4)); bad += check("a new one with notes: asks SAVE A08 FIRST", ui.confirm == CF_BANK_LEAVE && ui.confirm_trk == 7u && is(42, 16));
    { char a[24], b[24]; confirm_text(a, b); bad += check("  in words", str_eq(a, "SAVE A08 FIRST?") && str_eq(b, "THEN LOAD A05")); }
    octup(); bad += check("  yes: A08 saved, then A05 is there", holds(7, 42) && is(41, 16) && pb.cur == 4 && !ui.confirm && !pb.kept);
    fill(43, 16); key(white(7)); octdn(); bad += check("  no: A08 is there, A05 as it was saved, the steps kept", is(42, 16) && holds(4, 41) && pb.kept);
    bank_back(); frame(); bad += check("  SAVE held: back, as A05's", is(43, 16) && pb.cur == 4);
    key(white(4)); ok = ui.confirm == CF_BANK_LEAVE; { char a[24], b[24]; confirm_text(a, b); ok &= str_eq(a, "SAVE A05?") && str_eq(b, "NO: LOAD SAVED ONE"); } octup();
    bad += check("its own key: asks, yes saves and stays", ok && is(43, 16) && holds(4, 43));
    key(white(9)); fill(44, 16); key(white(9)); { char a[24], b[24]; confirm_text(a, b); ok = str_eq(a, "SAVE A10?") && str_eq(b, "NO: NOT YET"); } octdn();
    bad += check("a new one's own key: no keeps writing, nothing wiped", ok && is(44, 16) && pb.cur == 9 && !bank_used(9));
    key(white(4)); octup(); fill(0, 0); trk[0].p[P_SLEN] = 16; key(white(9)); bad += check("a saved one cleared: never asks to save the nothing over it", !ui.confirm && is(44, 16) && holds(4, 43));
    /* after a power-off the steps are there and no pattern's: found, or asked about */
    bank_forget(); key(white(4)); bad += check("after a power-off, steps that are A10's: known again, no question", !ui.confirm && is(43, 16));
    bank_forget(); fill(45, 16); key(white(4)); { char a[24], b[24]; confirm_text(a, b); ok = str_eq(a, "SAVE IN A01 FIRST?") && str_eq(b, "THEN LOAD A05"); } octup();
    bad += check("  never saved: SAVE IN the first empty one", ok && holds(0, 45) && is(43, 16) && pb.cur == 4);
    bank_forget(); fill(46, 16); key(white(2)); { char a[24], b[24]; confirm_text(a, b); ok = str_eq(a, "KEEP THIS IN A03?") && str_eq(b, "NO: OPEN IT EMPTY"); } octup();
    bad += check("  never saved, an empty one: yes keeps it there", ok && holds(2, 46) && is(46, 16) && pb.cur == 2 && !bank_dirty());
    /* the music becomes something else while it asks */
    fill(47, 16); key(white(4)); ok = ui.confirm == CF_BANK_LEAVE; pb.ch = 9; ui_pch = 0; midi_event(0xC0u, 8, 7, 0); run_ms(64); n = bk_seq;
    bad += check("a program change while it asks: the question goes", ok && !ui.confirm && is(42, 16)); octup(); bad += check("  OCT+ then writes over nothing else", holds(2, 46) && holds(4, 43));
    key(white(2)); fill(48, 16); key(white(4)); bank_forget(); bad += check("a project loaded while it asks: gone too", !ui.confirm && holds(2, 46));
    key(white(2)); octdn(); key(white(2)); fill(49, 16); key(white(11)); seq_start(); render(64); octup(); bad += check("started while it asks: nothing written, nothing lost", is(49, 16) && holds(2, 46) && !bank_used(11)); seq_stop(); run_ms(64);
    /* playing: never asks */
    key(white(2)); octdn(); bank_go(2, PB_AT_END); fill(50, 16); seq_start(); render(64); for (i = 0; i < 40u && trk[0].seq_idx != 5u; i++) run_ms(32);
    key(white(11)); ok = !ui.confirm && is(50, 16) && pb.armed == PB_AT_END && pb.next == 11; sw = pb.swaps; for (i = 0; i < 300u && pb.armed; i++) { k = trk[0].seq_idx; run_ms(16); }
    bad += check("playing: an empty one waits for the loop's end, no question, then blank", ok && k == 15u && pb.swaps == (uint8_t)(sw + 1u) && blank() && pb.cur == 11 && song.playing && pb.kept);
    fill(51, 16); key(white(11)); bad += check("  its own key while it plays: the new notes stay", is(51, 16) && !pb.armed);
    key(white(4)); key(white(11)); run_ms(4000); bad += check("  .. and takes back a switch that waits", is(51, 16) && !pb.armed);
    midi_event(0xC0u, 8, 40, 0); run_ms(64); bad += check("  a program change to an empty one: still nothing", is(51, 16) && !pb.armed && pb.cur == 11); seq_stop(); run_ms(64);
    kept_idea.to = 0; bk_sel = 11; ok = !bank_used(11); for (i = 0; i < 11u; i++) if (!bank_used(i)) { pb_capture(&q); bank_write(i, &q); }
    bad += check("ANSWER's and MUTATE's next empty one is never the one being written in", ok && hold_room() == 12u);
    /* any order of presses against a plain model: what is saved, what plays, what was kept */
    { static uint32_t mod[PB_N], liv, sav, cur, kep, h = 11, wrong = 0, asks = 0, note = 1; static const uint8_t SPOT[6] = {0, 1, 2, 16, 17, 40};
      BANKS_FLASH(); bank_boot(); bank_forget(); pb.kept = 0; fill(0, 0); bk_sig = 0; memset(mod, 0, sizeof mod); liv = sav = 0; cur = PB_NONE; kep = 0; (void)kep;
      #define LIVE(x) do { liv = (x); if (liv) { fill(0, 0); trk[0].step[0].n = 1; trk[0].step[0].time = ST_NOTE; trk[0].step[0].note[0] = (uint8_t)(liv & 127u); trk[1].step[0].n = 1; trk[1].step[0].time = ST_NOTE; trk[1].step[0].note[0] = (uint8_t)(liv >> 7 & 127u); } else fill(0, 0); { uint32_t z; for (z = 0; z < NTRK; z++) trk[z].p[P_SLEN] = 16; } } while (0)
      for (i = 0; i < 6000u; i++) {
        uint32_t id, r, before, dirty; h = h * 1664525u + 1013904223u; r = h >> 24; id = SPOT[(h >> 12) % 6u];
        if (r < 90u) { LIVE(note); note = note % 16000u + 1u; frame(); }
        else if (r < 100u) { LIVE(0); frame(); }
        else if (r < 125u) { bk_sel = (uint8_t)id; ui.act = 4; if (mod[id] && id != cur) { octup(); wrong += ui.confirm != CF_BANK_OVR; octup(); } else octup(); mod[id] = liv ? liv : 0xFFFFu; cur = id; sav = liv; }
        else { before = liv; bk_sel = (uint8_t)(id / 16u * 16u + bk_sel % 16u);
          if (cur == PB_NONE && liv) { uint32_t z; for (z = 0; z < PB_N; z++) if (mod[z] == liv) { cur = z; sav = liv; break; } }
          dirty = liv && (cur == PB_NONE || liv != sav); key(white(id % 16u));
          wrong += (ui.confirm == CF_BANK_LEAVE) != (dirty != 0);
          if (dirty) { uint32_t to = cur, own = id == cur, z; asks++; wrong += liv != before; if (to == PB_NONE) { to = id; for (z = 0; z < PB_N && mod[to]; z++) to = (id / 16u * 16u + z) % PB_N; }
            wrong += ui.confirm_trk != to;
            if (h & 0x100u) { octup(); mod[to] = liv; if (to == id) { cur = id; sav = liv; } else { liv = sav = mod[id] == 0xFFFFu ? 0 : mod[id]; cur = id; } }
            else { octdn(); if (own && !mod[id]) ; else { liv = sav = mod[id] == 0xFFFFu ? 0 : mod[id]; cur = id; bank_back(); frame(); wrong += trk[0].step[0].note[0] != (before & 127u) || trk[1].step[0].note[0] != (before >> 7 & 127u); if (own) { liv = before; sav = 0xFFFFFFu; } else { liv = before; cur = pb.kept_id < PB_N ? pb.kept_id : PB_NONE; sav = 0xFFFFFFu; } } } }
          else if (id == cur && !mod[id]) ;
          else { liv = sav = mod[id] == 0xFFFFu ? 0 : mod[id]; cur = id; } }
        wrong += ui.confirm != 0 || pb.cur != cur || (liv ? trk[0].step[0].note[0] != (liv & 127u) || trk[1].step[0].note[0] != (liv >> 7 & 127u) : !blank());
        for (k = 0; k < 6u; k++) wrong += bank_used(SPOT[k]) != (mod[SPOT[k]] != 0);
        if (!(i % 50u)) for (k = 0; k < 6u; k++) if (mod[SPOT[k]] && mod[SPOT[k]] != 0xFFFFu) wrong += !holds(SPOT[k], mod[SPOT[k]] & 127u);
        if (wrong) { printf("ui:   move %u wrong (r %u id %u)\n", i, r, id); break; }
      }
      printf("ui:   %u moves, %u questions\n", i, asks);
      bad += check("6000 random presses, saves and answers: never a note lost or a pattern wrong", !wrong && asks > 800u); }
    return bad;
}
/* 4.5.1: the pattern on now erased: its notes go too, SAVE held brings them back; another one's leaves the notes alone */
static void erase_sel(void) { ui.act = 3; octup(); octup(); }
static int erase_test(void)
{
    int bad = 0, ok; char a[24], b[24]; uint32_t n;
    BANKS_FLASH(); bank_boot(); bank_forget(); pb.kept = 0; ui.confirm = 0; ui.home = 0; go_title("BANKS"); bk_sel = 0; fill(0, 0); motion.count = 0;
    key(white(1)); fill(40, 16); ui.act = 4; octup(); key(white(2)); fill(50, 8); ui.act = 4; octup(); key(white(1));
    turn(EN_K3, 1); octup(); b[0] = 0; confirm_text(a, b);
    bad += check("4.5.1 KNOB 3, OCT+: ERASE A02?, and how to undo", ui.confirm == CF_BANK_ERASE && str_eq(a, "ERASE A02?") && str_eq(b, "HOLD SAVE TO UNDO") && is(40, 16));
    octdn(); bad += check("  no: nothing changed", bank_used(1) && is(40, 16) && pb.cur == 1);
    erase_sel(); bad += check("  yes: erased, and the notes gone too", !bank_used(1) && blank() && pb.cur == 1 && !bank_dirty() && pb.kept);
    seq_start(); run_ms(300); ok = song.playing && blank(); seq_stop(); run_ms(64); bad += check("  PLAY: silent", ok);
    bank_back(); frame(); bad += check("SAVE held: the notes are back, not saved yet", is(40, 16) && pb.cur == 1 && !bank_used(1) && bank_dirty());
    ui.act = 4; octup(); bad += check("  OCT+ saves them there again", holds(1, 40));
    turn(EN_PRESET, 1); n = pb.swaps; octdn(); go_title("BANKS"); bk_sel = 2; erase_sel();
    bad += check("another pattern erased: what is on now stays", !bank_used(2) && is(40, 16) && pb.cur == 1 && pb.swaps == (uint8_t)n && holds(1, 40));
    trk[0].step[3].note[0] = 77; bk_sel = 1; erase_sel(); ok = blank(); bank_back(); frame();
    bad += check("erased with changes not saved: they come back as they were", ok && trk[0].step[3].note[0] == 77 && pb.cur == 1);
    ui.act = 4; bk_sel = 1; octup(); bank_forget(); bk_sel = 1; erase_sel();
    bad += check("after a power-off, its own steps still on: gone too", !bank_used(1) && blank() && pb.cur == 1);
    fill(60, 16); bk_sel = 0; ui.act = 4; octup(); bk_sel = 0; erase_sel(); bad += check("A01 is no exception", !bank_used(0) && blank());
    fill(61, 16); key(white(5)); ok = ui.confirm == CF_BANK_LEAVE && ui.confirm_trk == 0u; octup(); bad += check("new notes in the erased one: asked about, saved", ok && holds(0, 61));
    fill(62, 16); motion.count = 1; motion.event[0].place = 3; motion.event[0].param = P_REV; motion.event[0].value = 9; ui.act = 4; octup(); erase_sel(); ok = !motion.count; bank_back(); frame();
    bad += check("the automation goes and comes back with them", ok && motion.count == 1 && is(62, 16)); motion.count = 0;
    fill(63, 16); ui.act = 4; octup(); n = bk_seq; seq_start(); render(64); ui.act = 3; octup(); ok = !ui.confirm && bk_seq == n && is(63, 16) && bank_used(5); seq_stop(); run_ms(64);
    bad += check("playing: nothing erased", ok);
    return bad;
}
int main(void)
{
    int bad = 0, ok; uint32_t i, k, n;
    static chain_pattern_t q, r;
    BANKS_FLASH();
    ui_power_on(); bank_boot(); go_title("BANKS");
    bad += check("SEQ > BANKS is there; SAVE picked", str_eq(cur_page()->title, "BANKS") && ui.act == 4u);
    /* GRAVEDRIFT 4: no start-up sequence: A01 is as empty as any other until something is saved there */
    gb_scene_load(0); bank_boot(); go_title("BANKS");
    for (ok = !bank_used(0) && bank_fetch(0, &q) == 1u, i = 0; i < NTRK; i++) ok &= seq_is_empty(&trk[i]);
    bad += check("power-on: no notes, and A01 is empty", ok);
    fill(40, 16); n = gates(); key(white(1));
    bad += check("never saved, an empty pattern's key: asks to keep it there, silent", is(40, 16) && gates() == n && bk_sel == 1 && ui.confirm == CF_BANK_LEAVE && ui.confirm_trk == 1u);
    octdn(); bad += check("  no: A02 opens blank, nothing written, the steps kept", blank() && pb.cur == 1 && !bank_used(1) && pb.kept && !ui.confirm);
    bank_back(); frame(); bad += check("  SAVE held: they are back", is(40, 16) && pb.cur == PB_NONE);
    pb.cur = 0; bk_sel = 0; ui.act = 4u;
    octup(); bad += check("OCT+ saves A01", bank_used(0) && pb.cur == 0);
    fill(50, 16); turn(EN_PRESET, 1); octup();        /* (the knob only picks: a copy into it) */
    bad += check("the next steps into A02", bank_used(1) && pb.cur == 1);
    key(white(0)); bad += check("stopped: A01 comes at once", is(40, 16) && pb.cur == 0);
    key(blk(3)); bad += check("the 4th black key: bank D", bk_sel == 48u);
    fill(60, 8); turn(EN_PRESET, 15); octup();
    bad += check("D16 saved", bank_used(63) && pb.cur == 63);
    key(blk(0)); key(white(0));
    song.g[G_BPM] = 97; seq_start(); render(64);
    for (i = 0; i < 40u && trk[0].seq_idx != 5u; i++) run_ms(32);
    key(white(1)); ok = is(40, 16) && pb.armed == PB_AT_END && pb.next == 1;
    bad += check("playing: a key waits, the old one plays on", ok);
    for (i = 0; i < 200u && pb.armed; i++) { k = trk[0].seq_idx; run_ms(16); }
    bad += check("it comes at the end of the loop, all from step 1", k == 15u && is(50, 16) && trk[0].seq_idx == 0 && trk[3].seq_idx == 0 && song.playing);
    for (i = 0; i < 40u && trk[0].seq_idx != 4u; i++) run_ms(32);
    key(white(0)); key(white(0)); run_ms(200);
    bad += check("pressed twice: at the next step", is(40, 16) && !pb.armed);
    /* the beat keeps its time: over 6 switches the steps fall where they would have without any */
    { uint32_t t0, a = 0, sum = 0, d; ok = 1; seq_stop(); key(white(0)); seq_start(); events_block(32); t0 = step_samples(&trk[0], div_samples(2), 0);
      for (n = 0; n < 6u; n++) { uint32_t sw = pb.swaps; bank_go((n + 1u) & 1u, PB_AT_END); while (sw == pb.swaps && a < 4000000u) { events_block(32); a += 32; } sum += 16u; frame(); }
      d = a - (sum * t0 + 0u); printf("ui:   6 switches: %u samples, %u steps of %u; the last loop is %u in\n", a, sum, t0, trk[0].seq_pos);
      ok = a - trk[0].seq_pos == sum * t0 && trk[0].seq_pos < 32u && trk[3].seq_pos == trk[0].seq_pos; bad += check("6 switches: the beat stays in time to the sample", ok); run_ms(32); }
    /* program changes */
    pb.ch = 9; ui_pch = 0; for (i = 0; i < 40u && trk[0].seq_idx != 3u; i++) run_ms(32);
    midi_event(0xC0u, 8, 63, 0); run_ms(32);
    bad += check("program change 63 on ch 9: D16 waits", pb.armed && pb.next == 63);
    for (i = 0; i < 300u && pb.armed; i++) run_ms(16);
    bad += check(".. and comes at the loop's end", is(60, 8));
    midi_event(0xC0u, 15, 0, 0); run_ms(64); bad += check("another channel (the P-6's 16): nothing", !pb.armed && pb.cur == 63);
    midi_event(0xC0u, 8, 30, 0); run_ms(64); bad += check("an empty pattern asked for: the music goes on", !pb.armed && pb.cur == 63 && song.playing);
    midi_event(0xC0u, 8, 64, 0); run_ms(64); bad += check("64 and up: nothing", !pb.armed && pb.cur == 63);
    seq_stop(); run_ms(32); seq_start(); render(64); midi_event(0xC0u, 8, 0, 0); run_ms(48);
    bad += check("a program change just after Start: in at once, in time", is(40, 16) && trk[0].seq_idx == 0 && !pb.armed);
    seq_stop(); run_ms(32); midi_event(0xC0u, 8, 1, 0); run_ms(32);
    bad += check("stopped: a program change is there for PLAY", is(50, 16));
    /* 16 on both */
    ui_pch = 16; run_ms(32); midi_event(0xC0u, 15, 0, 0); run_ms(32); bad += check("PATTERN CH 16: follows the P-6's channel", is(40, 16));
    ui_pch = 17; run_ms(32); midi_event(0xC0u, 15, 1, 0); run_ms(32); bad += check("PATTERN CH OFF: nothing", is(40, 16)); ui_pch = 0;
    /* unsaved work */
    trk[0].step[3].note[0] = 77; go_title("BANKS"); key(white(1)); bad += check("unsaved steps: a key asks first, nothing loaded yet", ui.confirm == CF_BANK_LEAVE && ui.confirm_trk == 0u && trk[0].step[3].note[0] == 77); octdn();
    bad += check("unsaved steps kept as a key switches", is(50, 16) && pb.kept);
    bank_back(); frame(); bad += check("SAVE held: they are back", is(40, 16) && trk[0].step[3].note[0] == 77 && !pb.kept);
    key(white(1)); octdn(); bad += check("kept again", pb.kept); bank_back(); frame();
    key(white(1)); octdn(); key(white(0)); bad += check("saved patterns are not \"unsaved\"", is(40, 16) && trk[0].step[3].note[0] == 43 - 3); bank_back(); frame();
    bad += check("two switches later still there", trk[0].step[3].note[0] == 77);
    /* over another: the dialog */
    seq_stop(); frame(); fill(30, 4); key(blk(3)); bk_sel = 63; ui.act = 4; octup();
    bad += check("over another pattern: asks", ui.confirm == CF_BANK_OVR); octup(); bad += check("yes: saved", pb.cur == 63);
    ui.act = 3; octup(); octup(); bad += check("ERASE asks, then empty", !bank_used(63));
    bad += erase_test();
    /* playing: no write */
    go_title("BANKS"); fill(30, 4); seq_start(); render(64); ui.act = 4; n = bk_seq; octup(); bad += check("playing: no save", bk_seq == n); seq_stop(); frame();
    /* the fullest patterns, all 64, exact */
    ok = 1;
    for (i = 0; i < PB_N; i++) {
        uint32_t t, s, j; motion.count = 0;
        for (t = 0; t < NTRK; t++) for (s = 0; s < NSTEP; s++) { step_t *x = &trk[t].step[s]; memset(x, 0, sizeof *x); x->n = 4; x->vel = (uint8_t)(1 + (i + s) % 127u); for (j = 0; j < 4u; j++) x->note[j] = (uint8_t)((i * 7u + s * 3u + t * 11u + j) & 127u); }
        for (j = 0; j < 100u; j++) { motion.event[j].place = (uint8_t)j; motion.event[j].param = P_REV; motion.event[j].value = (int8_t)(j % 100u); } motion.count = 100; motion.on = 5;
        pb_capture(&q); ok &= bank_write(i, &q) == 0 && bank_fetch(i, &r) == 0 && !memcmp(q.step, r.step, sizeof q.step) && !memcmp(q.timing, r.timing, sizeof q.timing) && r.motion.count == 100 && r.motion.on == 5 && !memcmp(q.motion.event, r.motion.event, 300);
    }
    bad += check("64 of the fullest patterns: each back exactly", ok);
    bank_boot(); ok = 1; for (i = 0; i < PB_N; i++) ok &= bank_fetch(i, &r) == 0 && r.step[0][0].note[1] == ((i * 7u + 1u) & 127u);
    bad += check(".. and after a power-off", ok);
    for (i = 0; i < NSTEP; i++) { q.step[0][i].hit = q.step[1][i].hit = 1; q.step[0][i].flags = 1; }
    memset(st_buf, 0, 4); bad += check("past what fits: refused, the old one kept", bank_write(5, &q) == 2 && bank_fetch(5, &r) == 0 && !r.step[0][0].hit);
    /* a power cut after any program or erase */
    fill(20, 16); pb_capture(&q); ok = 1;
    for (k = 0; k < 20u; k++) {
        chain_pattern_t old, nb; uint32_t rc;
        bank_fetch(8, &old); bank_fetch(9, &nb); q.step[0][0].note[0] = (uint8_t)(k + 1u);
        BANKS_CUT(k); rc = bank_write(8, &q); BANKS_CUT(~0u); bank_boot();
        ok &= bank_fetch(8, &r) == 0 && (rc ? !memcmp(r.step, old.step, sizeof r.step) : r.step[0][0].note[0] == k + 1u);
        ok &= bank_fetch(9, &r) == 0 && !memcmp(r.step, nb.step, sizeof r.step);
    }
    bad += check("a power cut at any write: the old pattern whole, its neighbour too", ok);
    { uint8_t seen[60] = {0}; n = 0; for (i = 0; i < 84u; i++) { bank_write(0, &q); if (!seen[bk_last]++) n++; } bad += check("84 saves of one pattern spread over the spare sectors", n >= 28u); }
    /* the editor's backup: all 64 out, wiped, back again */
    { static uint8_t img[32][ST_PAYLOAD_MAX]; static chain_pattern_t w[PB_N]; uint8_t a[8]; uint32_t len, id, seq, got;
      for (i = 0; i < PB_N; i++) { q.step[0][0].note[0] = (uint8_t)(i + 1u); if (i == 7u || i == 20u || i == 21u) bank_write(i, 0); else bank_write(i, &q); bank_fetch(i, &w[i]); }
      a[0] = 1; got = ask(ED_BACKUP_LIST, a, 1); ok = got == 3u + 32u * 11u && !rep[1] && rep[2] == 32u;
      for (i = 0; i < 32u && ok; i++) { ok &= rep[3u + i * 11u] == 64u + i && ed_bk_r32(rep + 4 + i * 11u) == (i == 10u ? 0u : ST_PAYLOAD_MAX); }
      bad += check("backup: LIST 1 lists the 32 pairs, the empty one as 0", ok);
      ask(ED_BACKUP_LIST, a, 0); bad += check("backup: LIST alone lists the 13 as before", !rep[1] && rep[2] == 13u);
      for (ok = 1, i = 0; i < 32u; i++) for (k = 0; i != 10u && k < ST_PAYLOAD_MAX; k += 256u) {
          a[0] = (uint8_t)(64u + i); w32(a + 1, k); a[6] = 0; a[7] = 2; ask(ED_BACKUP_GET, a, 8); ok &= !rep[1] && ed_unpack7(rep + 9, rep_n - 9u, img[i] + k, 256u) == 256u; }
      bad += check("backup: GET reads them", ok);
      a[0] = 96; w32(a + 1, 0); ask(ED_BACKUP_GET, a, 8); bad += check("backup: past the last pair refused", rep[1] == 1u);
      seq = bk_seq; for (ok = 1, i = 0; i < 32u; i++) ok &= !put_pair(i, img[i], i == 10u ? 0u : ST_PAYLOAD_MAX);
      bad += check("restore over the same patterns: nothing written", ok && bk_seq == seq);
      BANKS_FLASH(); bank_boot(); fill(33, 16); bank_write(20, &q);   /* (another FM-1: its own A.. in the pair that is empty in the file) */
      for (ok = 1, i = 0; i < 32u; i++) ok &= !put_pair(i, img[i], i == 10u ? 0u : ST_PAYLOAD_MAX);
      ok &= is(33, 16) && pb.cur == PB_NONE; bank_boot();
      for (i = 0; i < PB_N; i++) { id = bank_fetch(i, &r); ok &= i == 7u || i == 20u || i == 21u ? id == 1u : !id && !memcmp(&r, &w[i], sizeof r); }
      bad += check("restore on a blank FM-1: all 64 as they were, the empty ones empty, after a power-off too; what plays stays", ok);
      img[3][300] ^= 1; img[3][0] = 200; img[3][1] = 1; seq = bk_seq; ok = put_pair(3, img[3], ST_PAYLOAD_MAX) == 2u && bk_seq == seq && !bank_fetch(6, &r) && !memcmp(&r, &w[6], sizeof r);
      bad += check("restore: what is no pattern is refused, the pair kept", ok);
      BANKS_CUT(5); len = put_pair(4, img[5], ST_PAYLOAD_MAX); BANKS_CUT(~0u); bank_boot(); bad += check("restore: a power cut keeps the pair", len == 4u && !bank_fetch(8, &r) && !memcmp(&r, &w[8], sizeof r));
      seq_start(); render(64); bad += check("restore: refused while playing", put_pair(1, img[1], ST_PAYLOAD_MAX) == 3u); seq_stop(); frame(); }
    /* a held note of the sequence sounds on through every sound browsed */
    { int32_t o[2 * CTL]; uint32_t j; ui_power_on(); gb_scene_load(GB_NSCENE - 1u); song.sel = 3; seq_start();   /* (DUNGEON) */ run_ms(200); ok = 1;
      for (i = 0; i < 130u; i++) { host_enc[panel.enc[EN_PRESET] % 7u] += panel.dir[EN_PRESET]; frame(); for (j = 0; j < 40u; j++) mix_block(o, CTL); run_ms(100);
        if (!drum_track(TSEL) && TSEL->seq_n) { uint32_t a = 0; for (j = 0; j < NVOICE; j++) a += TSEL->v[j].active; ok &= a != 0u || !TSEL->p[P_SUS]; } }
      seq_stop(); bad += check("two laps of PRESETS under a held note: it always sounds on", ok); }
    /* a song still plays from the projects */
    bad += check("no user sample slot is read", !usr_nz[0] && !usr_nz[1] && !usr_nz[2]);
    bad += press_test();
    puts(bad ? "BANKS TEST FAILED" : "banks tests passed"); return bad != 0;
}
