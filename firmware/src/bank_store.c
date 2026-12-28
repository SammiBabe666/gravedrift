/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* PATTERN BANKS in flash (banks.c): the 64 patterns, in the 240 KiB GHOULBOX gives to the three user sample slots
 * (0xA0000..0xDBFFF, eng_sample.c; with GB_BANKS those slots stay empty and the editor cannot write them).
 *
 * 60 sectors. A sector holds two neighbours (A01 A02, A03 A04 ..: a "pair", 32 of them) in storage.c's form: the
 * payload from offset 256, then the commit record at 0, written last. A save never touches the pair's current
 * sector: it writes both halves into a sector no pair uses, with a higher seq, so a power cut at any moment leaves
 * the pattern as it was; the 28 spare sectors take turns (wear). At boot only the 60 records are read.
 *
 * Half a sector: BK_HALF (1920) bytes, "pattern as bytes" (bk_pack): the engines, LEN DIV SWING GATE, QUANTIZE, for
 * each track a bit per step that is not empty and those steps, 3 bytes + the notes + what else the step has, then
 * the automation. 64 steps of 4-note chords on all four tracks fit with 120 automation points; a pattern that does
 * not fit is refused (rc 2), never cut. */
#if FELUCCA_FLASH && GB_BANKS
#define BK_BASE SMP_USER_BASE
#define BK_SECTORS (SMP_USER_SLOTS * SMP_USER_SIZE / ST_SECTOR)
#define BK_PAIRS (PB_N / 2u)
#define BK_HALF (ST_PAYLOAD_MAX / 2u)
#define BK_TYPE 0x4B42u                              /* commit record type "BK" (never a storage.c object) */
#define BK_VER 1u
_Static_assert(BK_SECTORS == 60u && BK_PAIRS == 32u && BK_HALF == 1920u, "pattern bank layout");
static uint8_t bk_at[BK_PAIRS] __attribute__((section(".pool")));    /* a pair's sector + 1, 0 = none */
static uint8_t bk_has[BK_PAIRS] __attribute__((section(".pool")));   /* .. bit h: its half h holds a pattern */
static uint32_t bk_seq;                                              /* the newest record's */
static uint8_t bk_last;                                              /* .. and its sector */

static uint32_t bk_off(uint32_t s) { return BK_BASE + s * ST_SECTOR; }

typedef struct { uint8_t *b; uint32_t n, max; } bk_w_t;
static void bk_put(bk_w_t *w, uint32_t v)
{
    if (w->n < w->max)
        w->b[w->n] = (uint8_t)v;
    w->n++;
}
/* a step with nothing to keep: a rest, no notes, no flags */
static int bk_empty(const step_t *s)
{
    return !s->n && !s->hit && s->time == ST_REST && !s->flags && !s->probability;
}
enum { BKF_FLAGS = 0x20, BKF_HIT = 0x40, BKF_PROB = 0x80 };   /* a step's first byte: n | time << 3 | these */
/* q as bytes into b (max); its length, 0 = it does not fit */
static uint32_t bk_pack(uint8_t *b, uint32_t max, const chain_pattern_t *q, const uint8_t *eng)
{
    bk_w_t w = {b, 0, max};
    uint32_t t, i, j;
    bk_put(&w, 0);                                    /* the length, at the end */
    bk_put(&w, 0);
    bk_put(&w, BK_VER);
    for (t = 0; t < NTRK; t++) {
        uint8_t m[NSTEP / 8u] = {0};
        bk_put(&w, eng[t]);
        for (i = 0; i < 4u; i++)
            bk_put(&w, (uint32_t)(q->timing[t][i] + 64));
        bk_put(&w, q->qnt[t]);
        for (i = 0; i < NSTEP; i++)
            if (!bk_empty(&q->step[t][i]))
                m[i / 8u] |= (uint8_t)(1u << (i % 8u));
        for (i = 0; i < sizeof m; i++)
            bk_put(&w, m[i]);
        for (i = 0; i < NSTEP; i++) {
            const step_t *s = &q->step[t][i];
            uint32_t n = s->n > 4u ? 4u : s->n;
            if (bk_empty(s))
                continue;
            bk_put(&w, n | (uint32_t)s->time << 3 | (s->flags ? BKF_FLAGS : 0u) | (s->hit ? BKF_HIT : 0u) |
                           (s->probability ? BKF_PROB : 0u));
            bk_put(&w, s->vel);
            for (j = 0; j < n; j++)
                bk_put(&w, s->note[j]);
            if (s->flags)
                bk_put(&w, s->flags);
            if (s->hit) {
                bk_put(&w, s->hit);
                bk_put(&w, s->acc);
            }
            if (s->probability)
                bk_put(&w, s->probability);
        }
    }
    bk_put(&w, q->motion.on);
    bk_put(&w, q->motion.count);
    for (i = 0; i < q->motion.count && i < MOTION_MAX; i++) {
        bk_put(&w, q->motion.event[i].place);
        bk_put(&w, q->motion.event[i].param);
        bk_put(&w, (uint8_t)q->motion.event[i].value);
    }
    if (w.n > max)
        return 0;
    b[0] = (uint8_t)w.n;
    b[1] = (uint8_t)(w.n >> 8);
    return w.n;
}
/* .. and back, every value inside its range; 0 = not a pattern */
static int bk_unpack(chain_pattern_t *q, uint8_t *eng, const uint8_t *b)
{
    uint32_t n = (uint32_t)b[0] | (uint32_t)b[1] << 8, p = 3, t, i, j;
    if (n < 3u + NTRK * 14u + 2u || n > BK_HALF || b[2] != BK_VER)
        return 0;
#define BK_GET() (p < n ? b[p++] : (p++, 0u))
    memset(q, 0, sizeof *q);
    for (t = 0; t < NTRK; t++) {
        uint8_t m[NSTEP / 8u];
        eng[t] = (uint8_t)BK_GET();
        for (i = 0; i < 4u; i++)
            q->timing[t][i] = (int16_t)clamp((int32_t)BK_GET() - 64, TP[P_SLEN + i].min, TP[P_SLEN + i].max);
        q->qnt[t] = BK_GET() != 0;
        for (i = 0; i < sizeof m; i++)
            m[i] = (uint8_t)BK_GET();
        for (i = 0; i < NSTEP; i++) {
            step_t *s = &q->step[t][i];
            uint32_t h;
            s->time = ST_REST;
            if (!((m[i / 8u] >> (i % 8u)) & 1u))
                continue;
            h = BK_GET();
            s->n = (uint8_t)(h & 7u);
            s->time = (uint8_t)((h >> 3) & 3u);
            s->vel = (uint8_t)(BK_GET() & 127u);
            for (j = 0; j < s->n && j < 4u; j++)
                s->note[j] = (uint8_t)BK_GET();
            if (h & BKF_FLAGS)
                s->flags = (uint8_t)BK_GET() & (3u | SF_RATCH | SF_NUDGE);
            if (h & BKF_HIT) {
                s->hit = (uint8_t)BK_GET();
                s->acc = (uint8_t)BK_GET();
            }
            if (h & BKF_PROB)
                s->probability = (uint8_t)BK_GET();
            if (s->probability > 101u)
                s->probability = 0;
        }
        proj_steps(q->step[t]);
    }
    q->motion.on = (uint8_t)BK_GET();
    q->motion.count = (uint8_t)BK_GET();
    if (q->motion.count > MOTION_MAX)
        return 0;
    for (i = 0; i < q->motion.count; i++) {
        q->motion.event[i].place = (uint8_t)BK_GET();
        q->motion.event[i].param = (uint8_t)BK_GET();
        q->motion.event[i].value = (int8_t)BK_GET();
    }
#undef BK_GET
    return p == n && motion_valid(&q->motion);
}

static int bk_head(uint32_t s, st_hdr_t *h)          /* sector s holds a pair (its record whole): 1 */
{
    return !st_read(bk_off(s), h, sizeof *h) && h->magic == ST_MAGIC && h->type == BK_TYPE && h->slot < BK_PAIRS &&
           h->len == ST_PAYLOAD_MAX && h->hcrc == st_crc32(h, sizeof *h - 4u);
}
static void bank_boot(void)
{
    uint32_t s, sq[BK_PAIRS];
    st_hdr_t h;
    memset(bk_at, 0, sizeof bk_at);
    memset(bk_has, 0, sizeof bk_has);
    bk_seq = bk_last = 0;
    for (s = 0; s < BK_SECTORS; s++) {
        if (!bk_head(s, &h))
            continue;
        if (!bk_at[h.slot] || h.seq > sq[h.slot]) {
            bk_at[h.slot] = (uint8_t)(s + 1u);
            bk_has[h.slot] = (uint8_t)(h.rsv[0] & 3u);
            sq[h.slot] = h.seq;
        }
        if (h.seq > bk_seq) {
            bk_seq = h.seq;
            bk_last = (uint8_t)s;
        }
    }
    if (bk_first) {                                   /* (the start-up piece is on the tracks: A01, if it is that) */
        bank_forget();
        bank_first();
    }
}
static int bank_stored(uint32_t id) { return id < PB_N && ((bk_has[id / 2u] >> (id & 1u)) & 1u); }
static int bank_used(uint32_t id) { return !id || bank_stored(id); }   /* (A01 with nothing saved: the start-up piece) */

/* pattern id -> q (playing too: reads only); 0 ok, 1 empty, 2 damaged. Automation of another engine's own controls is
 * left out, as a song does (chain_prepare) */
static uint32_t bank_fetch(uint32_t id, chain_pattern_t *q)
{
    uint8_t eng[NTRK];
    uint32_t i, n = 0;
    st_hdr_t h;
    if (!id && !bank_stored(0)) {                     /* GRAVEDRIFT 3: A01 as it comes (nola_seq.c) */
        memset(q, 0, sizeof *q);
        for (i = 0; i < NTRK; i++) {
            nola_steps(q->step[i], i);
            q->timing[i][0] = NOLA_LEN;
            q->timing[i][1] = 2;                      /* 1/16 */
            q->timing[i][2] = TP[P_SSWING].def;
            q->timing[i][3] = TP[P_SGATE].def;
            q->qnt[i] = TP[P_SQNT].def != 0;
        }
        return 0;
    }
    if (!bank_used(id))
        return 1;
    if (!bk_head(bk_at[id / 2u] - 1u, &h) || st_read(bk_off(bk_at[id / 2u] - 1u) + ST_PAYLOAD_OFF, st_buf, ST_PAYLOAD_MAX) ||
        st_crc32(st_buf, ST_PAYLOAD_MAX) != h.crc || !bk_unpack(q, eng, st_buf + (id & 1u) * BK_HALF))
        return 2;
    for (i = 0; i < q->motion.count; i++) {
        const motion_event_t v = q->motion.event[i];
        if (MOTION_ID(&v) < P_FM1_ATK || eng[v.place >> 6] == trk[v.place >> 6].eng_req)
            q->motion.event[n++] = v;
    }
    memset(&q->motion.event[n], 0, (MOTION_MAX - n) * sizeof q->motion.event[0]);
    q->motion.count = (uint8_t)n;
    return 0;
}

/* st_buf (its halves that hold a pattern: has) as pair's new sector; 0 ok, 3 a write failed (the pair as it was) */
static uint32_t bank_store_buf(uint32_t pair, uint32_t has)
{
    uint32_t i, j, s = 0, off;
    st_hdr_t h, chk;
    for (i = 1; i <= BK_SECTORS; i++) {               /* the next sector no pair uses, after the last one written */
        s = (bk_last + i) % BK_SECTORS;
        for (j = 0; j < BK_PAIRS && bk_at[j] != s + 1u; j++)
            ;
        if (j == BK_PAIRS)
            break;
    }
    if (st_erase(bk_off(s)))
        return 3;
    bk_last = (uint8_t)s;                             /* (a sector that fails: the next save takes the next one) */
    for (off = 0; off < ST_PAYLOAD_MAX; off += 256u)
        if (st_prog(bk_off(s) + ST_PAYLOAD_OFF + off, st_buf + off, 256u))
            return 3;
    h.magic = ST_MAGIC;
    h.type = BK_TYPE;
    h.slot = (uint16_t)pair;
    h.seq = bk_seq + 1u;
    h.len = ST_PAYLOAD_MAX;
    h.crc = st_crc32(st_buf, ST_PAYLOAD_MAX);
    h.rsv[0] = has;
    h.rsv[1] = 0xFFFFFFFFu;
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    if (st_read(bk_off(s) + ST_PAYLOAD_OFF, st_buf, ST_PAYLOAD_MAX) || st_crc32(st_buf, ST_PAYLOAD_MAX) != h.crc ||
        st_prog(bk_off(s), &h, sizeof h) || !bk_head(s, &chk) || memcmp(&chk, &h, sizeof h))
        return 3;                                     /* (the payload read back before the record makes it count) */
    bk_seq++;
    bk_at[pair] = (uint8_t)(s + 1u);
    bk_has[pair] = (uint8_t)has;
    return 0;
}

/* q into pattern id (q 0: erase it); stopped only: an erase holds the audio ~40 ms. 0 ok, 1 no flash, 2 too full, 3 a
 * write failed (the pattern as it was) */
static uint32_t bank_write(uint32_t id, const chain_pattern_t *q)
{
    uint32_t pair = id / 2u, half = id & 1u, i, has;
    uint8_t eng[NTRK];
    st_hdr_t h;
    if (!flash_ok || id >= PB_N)
        return 1;
    has = bk_has[pair];
    if (has & ~(1u << half)) {                        /* the neighbour goes along */
        if (!bk_head(bk_at[pair] - 1u, &h) || st_read(bk_off(bk_at[pair] - 1u) + ST_PAYLOAD_OFF, st_buf, ST_PAYLOAD_MAX))
            return 3;
        if (st_crc32(st_buf, ST_PAYLOAD_MAX) != h.crc)
            has = 0;                                  /* (damaged: nothing of it can be kept) */
    }
    if (!(has & ~(1u << half)))
        memset(st_buf, 0xFF, ST_PAYLOAD_MAX);
    memset(st_buf + half * BK_HALF, 0xFF, BK_HALF);
    has &= ~(1u << half);
    if (q) {
        for (i = 0; i < NTRK; i++)
            eng[i] = trk[i].eng_req;
        if (!bk_pack(st_buf + half * BK_HALF, BK_HALF, q, eng))
            return 2;
        has |= 1u << half;
    }
    return bank_store_buf(pair, has);
}

/* the editor's backup (editor_backup.c): pair p's sector as it is into st_buf -> ST_PAYLOAD_MAX, 0 = empty or damaged */
static uint32_t bank_pair_read(uint32_t p)
{
    st_hdr_t h;
    if (p >= BK_PAIRS || !bk_has[p] || !bk_head(bk_at[p] - 1u, &h) ||
        st_read(bk_off(bk_at[p] - 1u) + ST_PAYLOAD_OFF, st_buf, ST_PAYLOAD_MAX) || st_crc32(st_buf, ST_PAYLOAD_MAX) != h.crc)
        return 0;
    return ST_PAYLOAD_MAX;
}
/* .. and back (b 0: the pair becomes empty). Stopped only. Every pattern in b must be one (bk_unpack, into the song's
 * scratch); the same bytes already there: nothing is written. 0 ok, 2 not patterns, else a write failed. What plays is no
 * pattern's then (its steps stay) */
static uint32_t bank_pair_write(uint32_t p, const uint8_t *b)
{
    uint8_t eng[NTRK];
    uint32_t i, has = 0;
    if (p >= BK_PAIRS)
        return 2;
    bank_forget();                                     /* (chain.source[0] is free: nothing waits) */
    for (i = 0; b && i < 2u; i++) {
        const uint8_t *h = b + i * BK_HALF;
        if (h[0] == 0xFFu && h[1] == 0xFFu)
            continue;                                  /* (an empty half) */
        if (!bk_unpack(&chain.source[0], eng, h))
            return 2;
        for (uint32_t t = 0; t < NTRK; t++)
            if (eng[t] >= NENGINES)
                return 2;
        has |= 1u << i;
    }
    if (has == bk_has[p] && (!has || (bank_pair_read(p) && !memcmp(st_buf, b, ST_PAYLOAD_MAX))))
        return 0;
    if (!flash_ok)
        return 1;
    if (has)
        memcpy(st_buf, b, ST_PAYLOAD_MAX);
    else
        memset(st_buf, 0xFF, ST_PAYLOAD_MAX);
    return bank_store_buf(p, has);
}
#else
static void bank_boot(void) {}
static int bank_stored(uint32_t id) { (void)id; return 0; }
static int bank_used(uint32_t id) { (void)id; return 0; }
static uint32_t bank_fetch(uint32_t id, chain_pattern_t *q) { (void)id; (void)q; return 1; }
static uint32_t bank_write(uint32_t id, const chain_pattern_t *q) { (void)id; (void)q; return 1; }
#endif
