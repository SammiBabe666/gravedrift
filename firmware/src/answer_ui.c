/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3.3: HOME > ANSWER (in DREAM's place, its keys silent as there): variations of a phrase of the player's own.
 * The phrase: the selected track's steps 1..P (KNOB 1; found by an_guess). White keys 1..6 make an answer of a kind, any
 * other key one of any kind; again: another. It is heard (answer.c) and written nowhere until it is kept: KNOB 4 KEEP, then
 * OCT+. KNOB 3: after the phrase (steps P+1..2P, LEN grows to them; a question first if something is there), or to the
 * next empty pattern of the BANKS (stopped: flash), the phrase's place taken by the answer there. The phrase itself is
 * only ever read. SAVE held takes a keep back: the steps and LEN by the usual undo, a pattern by erasing it.
 * Notes move along the track's SCL and ROOT; with SCL CHR, along the notes the phrase itself uses. */
enum { AN_UP, AN_DOWN, AN_BACK, AN_SPARSE, AN_BUSY, AN_NEW, AN_KINDS };
#define AN_MAX 32u                                      /* a phrase's steps at most (twice: a whole track) */
static const char *const AN_NAME[AN_KINDS] = {"HIGHER", "LOWER", "BACKWARD", "SPARSER", "BUSIER", "NEW NOTES"};
static struct {
    uint8_t have;                                       /* an answer is there: its track + 1 */
    uint8_t kind, p;                                    /* .. its kind, its phrase's steps */
    uint8_t man;                                        /* KNOB 1's steps, 0: an_guess */
    uint8_t bank;                                       /* KNOB 3: to a pattern */
    uint8_t undo;                                       /* the pattern + 1 the last keep went to */
    uint8_t sel;                                        /* the track shown (another: KNOB 1 from the start) */
    uint8_t swaps;                                      /* pb.swaps as it was made */
    step_t step[AN_MAX];
} aw __attribute__((section(".pool")));
static void tl_undo_take(track_t *t);                   /* (ui_tools.c) */
static void tl_unlock(track_t *t, uint64_t was, uint32_t len);

static int answer_on(void) { return !ui.home && cur_page()->graph == GR_ANSWER; }
static int answer_keys_on(void) { return answer_on() && !ui.menu && !ui.confirm && !ui.layer; }
static int an_used(const step_t *s) { return s->time != ST_REST || s->hit; }
static int an_sounds(const step_t *s) { return s->time == ST_NOTE && (s->n || s->hit); }

/* the phrase: a track up to 32 steps long that is more than half full is one; else 4 8 16 or 32 steps, up to its last
 * note; the first 16 of a long piece (DREAM's). 0: nothing there */
static uint32_t an_guess(const track_t *t)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), n = len, p;
    while (n && !an_used(&t->step[n - 1u]))
        n--;
    if (!n)
        return 0;
    if (len <= AN_MAX && n * 2u > len)
        return len;
    for (p = 4; p < n; p *= 2u)
        ;
    return p > AN_MAX ? 16u : p;
}
static uint32_t an_phrase(void) { uint32_t g = an_guess(TSEL); return g && aw.man ? aw.man : g; }

/* the pitches (bit: C .. B) notes may move to */
static uint32_t an_mask(const track_t *t, uint32_t p)
{
    uint32_t m = 0, i, k;
    if (t->p[P_SCALE] > 0) {
        for (i = 0; i < 12u; i++)
            m |= (scale_mask(t) >> i & 1u) << (i + (uint32_t)t->p[P_ROOT]) % 12u;
        return m;
    }
    for (i = 0; i < p; i++)
        for (k = 0; t->step[i].time == ST_NOTE && k < t->step[i].n; k++)
            m |= 1u << t->step[i].note[k] % 12u;
    return m ? m : 0xFFFu;
}
/* a step's notes k places along the mask (k 0: onto it) */
static void an_move(step_t *s, int32_t k, uint32_t m)
{
    uint32_t i;
    for (i = 0; i < s->n && i < 4u; i++) {
        int32_t x = s->note[i], j = k;
        if (!j && !(m >> x % 12 & 1u))
            j = -1;
        while (j) {
            x += j > 0 ? 1 : -1;
            if (m >> (x + 120) % 12 & 1u)
                j += j > 0 ? -1 : 1;
        }
        while (x > 100) x -= 12;
        while (x < 28) x += 12;
        s->note[i] = (uint8_t)x;
    }
}
/* step i and the ties after it, below p: silent */
static void an_drop(step_t *d, uint32_t i, uint32_t p)
{
    do step_clear(&d[i]); while (++i < p && d[i].time == ST_TIE);
}
static uint32_t an_rnd(uint32_t n) { return rng() % n; }

/* one answer of a kind to track t's first p steps */
static void an_make(step_t *d, const track_t *t, uint32_t p, uint32_t kind, uint32_t again)
{
    uint32_t m = an_mask(t, p), i, j, e, n = 0, drum = (uint32_t)drum_track(t), lanes = 0, last = 0;
    int32_t k;
    uint8_t map[NLANE];
    for (i = 0; i < 12u; i++)
        n += m >> i & 1u;
    k = (int32_t)(n > 4u ? 2u + an_rnd(n - 1u) : 1u + an_rnd(n));        /* HIGHER, LOWER: up to an octave */
    for (i = 0; i < p; i++) {
        d[i] = t->step[i];
        if (d[i].time == ST_NOTE)
            lanes |= d[i].hit;
    }
    for (i = 0; i < p && d[i].time == ST_TIE; i++)      /* (held over from the loop's end: not the answer's) */
        step_clear(&d[i]);
    for (j = 1u + an_rnd(NLANE - 1u), i = 0; i < NLANE; i++)      /* NEW NOTES on drums: every drum another */
        map[i] = (uint8_t)((i + j) % NLANE);
    if (kind == AN_BACK) {                              /* a note goes with its ties */
        for (j = 0, e = p; e; e = i) {
            for (i = e - 1u; i && t->step[i].time == ST_TIE; i--)
                ;
            for (n = i; n < e; n++)
                d[j++] = t->step[n];
        }
        for (i = 0; i < p && d[i].time == ST_TIE; i++)
            step_clear(&d[i]);
        if (again && !drum)
            kind = an_rnd(2) ? AN_UP : AN_DOWN;         /* (backwards is always the same: then moved too) */
        else if (again)
            kind = AN_SPARSE;
    }
    for (i = 0, n = 0; i < p; i++) {
        step_t *s = &d[i];
        if (an_sounds(s)) {
            if (kind == AN_SPARSE && n) {
                s->hit &= (uint8_t)rng();
                if (drum ? !s->hit && (!s->n || an_rnd(2)) : an_rnd(2)) {
                    an_drop(d, i, p);
                    continue;
                }
            }
            if (kind == AN_NEW) {
                uint32_t h = s->hit, a = s->acc;
                if (!drum)
                    an_move(s, (int32_t)an_rnd(7) - 3, m);
                for (s->hit = s->acc = 0, j = 0; j < NLANE; j++) {
                    s->hit |= (uint8_t)((h >> j & 1u) << map[j]);
                    s->acc |= (uint8_t)((a >> j & 1u) << map[j]);
                }
            }
            if (!drum && (kind == AN_UP || kind == AN_DOWN))
                an_move(s, kind == AN_UP ? k : -k, m);
            last = i;
            n++;
        } else if (kind == AN_BUSY && n && !an_rnd(3) &&        /* a gap, or a held note's middle: a softer one there */
                   (s->time == ST_REST || (i + 1u < p && d[i + 1u].time == ST_TIE))) {
            *s = d[last];
            s->vel = (uint8_t)((s->vel ? s->vel : 96u) * 3u / 4u);
            s->flags = 0;
            s->n = !drum && s->n ? 1u : 0u;
            s->acc = 0;
            s->hit = 0;
            if (drum || !s->n) {
                for (j = an_rnd(NLANE); lanes && !(lanes >> j & 1u); j = (j + 1u) % NLANE)
                    ;
                s->hit = (uint8_t)(1u << j);
            } else {
                an_move(s, (an_rnd(2) ? 1 : -1) * (int32_t)(1u + an_rnd(2)), m);
            }
        }
    }
    if (kind == AN_BUSY && again > 3u)                  /* (no room: a note twice) */
        step_set_ratchet(&d[last], 2);
    if (kind == AN_SPARSE && again > 3u)                /* (one long note: half as long) */
        for (i = p / 2u; i < p; i++)
            step_clear(&d[i]);
    for (i = 0; i < p && !drum && t->p[P_SCALE] > 0; i++)
        an_move(&d[i], 0, m);
}

/* the answer is over, unkept (another page or track, a song, recording, other music) */
static void answer_end(void)
{
    aw.have = 0;
    fm1_irq_off();
    an_quiet();
    fm1_irq_on();
}
static void answer_tick(void)
{
    if (!answer_on() || aw.sel != song.sel)
        aw.man = aw.undo = 0;
    aw.sel = song.sel;
    if (aw.have && (!answer_on() || song.sel + 1u != aw.have || chain_busy() || pb.swaps != aw.swaps ||
                    (song.rec && song.playing)))
        answer_end();
}
static void answer_go(uint32_t kind)
{
    track_t *t = TSEL;
    uint32_t p = an_phrase(), i, c, drum = (uint32_t)drum_track(t);
    step_t *was = aw.step, *b;
    static step_t d[AN_MAX] __attribute__((section(".pool")));
    ui.act = 4u;                                        /* (KEEP ready, after a question said no to as well) */
    if (chain_busy()) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    if (song.rec && song.playing) {
        ui_message("STOP RECORDING FIRST");
        return;
    }
    if (!p) {
        ui_message("PLAY A PHRASE FIRST");
        return;
    }
    if (kind >= AN_KINDS)
        kind = drum ? 2u + an_rnd(4) : an_rnd(6);
    if (drum && kind < AN_BACK) {
        ui_message("NOT FOR DRUMS");
        return;
    }
    if (aw.p != p)
        aw.have = 0;
    for (i = 0; i < 12u; i++) {                         /* another than the last, and than the phrase */
        an_make(d, t, p, kind, i + (kind == AN_BACK && aw.have && aw.kind == kind));
        if (memcmp(d, t->step, p * sizeof *d) && !(aw.have && !memcmp(d, was, p * sizeof *d)))
            break;
    }
    memcpy(aw.step, d, sizeof aw.step);
    aw.kind = (uint8_t)kind;
    aw.p = (uint8_t)p;
    aw.swaps = pb.swaps;
    aw.undo = 0;
    an.req = 0;                                         /* (from here the ISR leaves the other copy alone) */
    RING_PUBLISH();
    c = an.play ^ 1u;
    b = an_buf[c];
    memcpy(b, t->step, sizeof an_buf[0]);
    for (i = p; i < 2u * p; i++)
        b[i] = d[i - p];
    fm1_irq_off();
    if (!aw.have || an.live != song.sel + 1u)
        an_quiet();
    aw.have = (uint8_t)(song.sel + 1u);
    an.p = (uint8_t)p;
    an.len = (uint8_t)clamp(t->p[P_SLEN], (int32_t)(2u * p), NSTEP);
    if (song.playing) {
        an.req = aw.have;
    } else {
        an.play = (uint8_t)c;
        an.live = an.sreq = aw.have;
    }
    fm1_irq_on();
}
static void answer_keys(uint32_t notes)
{
    uint32_t k;
    for (k = 0; k < 27u; k++)
        if (notes >> k & 1u) {
            answer_go(key_black(k) ? AN_KINDS : key_place(k));
            return;
        }
}
static uint32_t answer_room(void)                       /* the next empty pattern: this bank's first; PB_N none */
{
    uint32_t i, b = bk_sel / PB_PATS * PB_PATS;
    for (i = 0; i < PB_N && bank_used((b + i) % PB_N); i++)
        ;
    return i < PB_N ? (b + i) % PB_N : PB_N;
}
/* kept, after the phrase (nothing there, or the question answered) */
static void answer_put(void)
{
    track_t *t;
    uint32_t i, p = aw.p;
    uint64_t r = 0;
    if (!aw.have || chain_busy())
        return;
    t = &trk[(aw.have - 1u) % NTRK];
    tl_undo_take(t);
    haunt_same();                                       /* (what it replaces leaves no ghosts) */
    fm1_irq_off();
    for (i = p; i < 2u * p; i++) {
        r |= (uint64_t)an_used(&t->step[i]) << i;
        step_clear(&t->step[i]);
    }
    for (; i < NSTEP && t->step[i].time == ST_TIE; i++) {   /* (4.0: the end of a long note that began in there) */
        r |= 1ull << i;
        step_clear(&t->step[i]);
    }
    tl_unlock(t, r, i);
    memcpy(&t->step[p], aw.step, p * sizeof(step_t));
    if (t->p[P_SLEN] < (int16_t)(2u * p))
        t->p[P_SLEN] = (int16_t)(2u * p);
    an.live = an.req = 0;                               /* (the track plays on as it did: the same steps, its own now) */
    fm1_irq_on();
    seq_heard_forget();
    aw.have = 0;
    aw.man = (uint8_t)p;
    ui_message("KEPT");
    str_cpy(ui.msg2, "[SAVE] HOLD TO UNDO", sizeof ui.msg2);
}
static void answer_keep(void)                           /* OCT+ */
{
    uint32_t i, id;
    if (!aw.have) {
        ui_message("PRESS A KEY FIRST");
        return;
    }
    if (!aw.bank) {
        for (i = aw.p; i < 2u * aw.p; i++)
            if (an_used(&TSEL->step[i])) {
                confirm_open(CF_ANSWER, aw.p);
                return;
            }
        answer_put();
        return;
    }
    id = answer_room();
    if (id >= PB_N) {
        ui_message("NO EMPTY PATTERN");
        return;
    }
    fm1_irq_off();
    an.sreq = 0;
    if (an.solo)
        seq_release(TSEL);
    an.solo = 0;
    fm1_irq_on();
    if (transport_busy()) {
        ui_message("STOP TO SAVE");
        return;
    }
    pb_capture(&chain.source[0]);
    memcpy(chain.source[0].step[song.sel], aw.step, aw.p * sizeof(step_t));
    if ((i = bank_write(id, &chain.source[0])) != 0) {
        ui_message(i == 2u ? "PATTERN TOO FULL" : "SAVE ERROR");
        return;
    }
    aw.undo = (uint8_t)(id + 1u);
    bank_say(id, " SAVED");
    str_cpy(ui.msg2, "[SAVE] HOLD TO UNDO", sizeof ui.msg2);
}
/* SAVE held: 1 = the last keep was a pattern, here: taken back */
static int answer_back(void)
{
    uint32_t id = aw.undo;
    if (!answer_on() || !id)
        return 0;
    if (transport_busy()) {
        ui_message("STOP TO UNDO");
        return 1;
    }
    aw.undo = 0;
    bank_put(id - 1u, 1);
    return 1;
}
static void answer_knob(uint32_t slot, int32_t s)
{
    if (slot == 0u && an_phrase()) {
        aw.man = (uint8_t)clamp((int32_t)(an_phrase() + (s > 0 ? 0u : 3u)) / 4 * 4 + (s > 0 ? 4 : -4), 4, AN_MAX);
        answer_end();                                   /* (another phrase) */
    } else if (slot == 2u) {
        aw.bank = s > 0;
    }
}
