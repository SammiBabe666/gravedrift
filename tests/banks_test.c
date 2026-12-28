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
static void octup(void) { press(B_OCTUP); }
int main(void)
{
    int bad = 0, ok; uint32_t i, k, n;
    static chain_pattern_t q, r;
    BANKS_FLASH();
    ui_power_on(); bank_boot(); go_title("BANKS");
    bad += check("SEQ > BANKS is there; SAVE picked", str_eq(cur_page()->title, "BANKS") && ui.act == 4u);
    /* GRAVEDRIFT 3: A01 with nothing saved there is the start-up sequence */
    gb_scene_load(0); bank_boot(); go_title("BANKS");
    { static step_t w[NSTEP]; ok = bank_used(0) && !bank_stored(0) && !bank_used(1) && pb.cur == 0 && !bank_fetch(0, &q);
      for (i = 0; i < NTRK; i++) { nola_steps(w, i); ok &= !memcmp(w, trk[i].step, sizeof w) && !memcmp(w, q.step[i], sizeof w) && !memcmp(q.timing[i], &trk[i].p[P_SLEN], sizeof q.timing[i]) && q.qnt[i] == (trk[i].p[P_SQNT] != 0); }
      bad += check("power-on: the start-up sequence plays and is A01", ok);
      fill(40, 16); key(white(0)); for (ok = 1, i = 0; i < NTRK; i++) { nola_steps(w, i); ok &= !memcmp(w, trk[i].step, sizeof w); }
      bad += check("A01's key brings it back", ok && pb.cur == 0 && bk_seq == 0); }
    fill(40, 16); n = gates(); key(white(1));
    bad += check("a key on an empty pattern only picks it, silent", is(40, 16) && gates() == n && bk_sel == 1);
    pb.cur = 0; bk_sel = 0; ui.act = 4u;
    octup(); bad += check("OCT+ saves A01", bank_used(0) && pb.cur == 0);
    fill(50, 16); key(white(1)); octup();
    bad += check("the next steps into A02", bank_used(1) && pb.cur == 1);
    key(white(0)); bad += check("stopped: A01 comes at once", is(40, 16) && pb.cur == 0);
    key(blk(3)); bad += check("the 4th black key: bank D", bk_sel == 48u);
    fill(60, 8); key(white(15)); octup();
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
    trk[0].step[3].note[0] = 77; go_title("BANKS"); key(white(1));
    bad += check("unsaved steps kept as a key switches", is(50, 16) && pb.kept);
    bank_back(); frame(); bad += check("SAVE held: they are back", is(40, 16) && trk[0].step[3].note[0] == 77 && !pb.kept);
    key(white(1)); bad += check("kept again", pb.kept); bank_back(); frame();
    key(white(1)); key(white(0)); bad += check("saved patterns are not \"unsaved\"", is(40, 16) && trk[0].step[3].note[0] == 43 - 3); bank_back(); frame();
    bad += check("two switches later still there", trk[0].step[3].note[0] == 77);
    /* over another: the dialog */
    seq_stop(); frame(); fill(30, 4); key(blk(3)); bk_sel = 63; ui.act = 4; octup();
    bad += check("over another pattern: asks", ui.confirm == CF_BANK_OVR); octup(); bad += check("yes: saved", pb.cur == 63);
    ui.act = 3; octup(); octup(); bad += check("ERASE asks, then empty", !bank_used(63));
    /* playing: no write */
    seq_start(); render(64); ui.act = 4; n = bk_seq; octup(); bad += check("playing: no save", bk_seq == n); seq_stop(); frame();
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
    puts(bad ? "BANKS TEST FAILED" : "banks tests passed"); return bad != 0;
}
