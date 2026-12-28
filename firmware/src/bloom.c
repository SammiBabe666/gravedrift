/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* BLOOM (GRAVEDRIFT 4, G_BLOOM, FX > REVERB KNOB 4): the breathing room. The reverb becomes a very large HALL, squeezed hard
 * (a compressor on the reverb alone, ~7 to 1), so its quiet end comes up as loud as its start. When a note begins the room
 * leans back, then rises behind it. A held note does not keep it down: only a note's start counts (voice.c trk_note_on),
 * not a ghost's (haunt.c). 0: nothing runs, the sound is bit for bit as without it.
 * The player's own REVERB and TAPE are never written: what sounds is worked out here from them and BLOOM (glided, so the
 * knob does not step), towards SIZE 112, DAMP 70, TAPE 35, and never below the player's own SIZE and TAPE. */
#define BL_SIZE 112
#define BL_DAMP 70
#define BL_TAPE 35
static struct {
    int32_t b;                          /* BLOOM now, Q8 (0 .. 127 << 8) */
    int32_t env, g, duck;               /* the reverb's level, the gain (Q12), the lean (Q24, 1.0 = a note just began) */
    volatile uint8_t hit;               /* a note began */
    uint8_t rtype, rsize, rdamp, tape;  /* what sounds this block */
} bloom = {.g = 4096};

static void bloom_begin(void)           /* once a block, before the buses */
{
    int32_t to = song.g[G_BLOOM] << 8, d = to - bloom.b, b;
    bloom.b += d > 96 ? 96 : d < -96 ? -96 : d;          /* (all the way in ~0.25 s) */
    b = bloom.b >> 8;
    bloom.rtype = (uint8_t)(bloom.b ? 2 : song.g[G_RTYPE] >= 0 && song.g[G_RTYPE] <= 2 ? song.g[G_RTYPE] : 0);
    bloom.rsize = (uint8_t)song.g[G_RSIZE];
    bloom.rdamp = (uint8_t)song.g[G_RDAMP];
    bloom.tape = (uint8_t)song.g[G_TAPE];
    if (bloom.b) {
        if (bloom.rsize < BL_SIZE)
            bloom.rsize = (uint8_t)(bloom.rsize + (BL_SIZE - bloom.rsize) * b / 127);
        bloom.rdamp = (uint8_t)(bloom.rdamp + (BL_DAMP - bloom.rdamp) * b / 127);
        if (bloom.tape < BL_TAPE)
            bloom.tape = (uint8_t)(bloom.tape + (BL_TAPE - bloom.tape) * b / 127);
    }
}

/* in: the reverb alone, added to out */
static __attribute__((noinline)) void bloom_block(const int32_t *in, int32_t *out, uint32_t n)
{
    int32_t pk = 0, l2, g, dg, i, wet = bloom.b;         /* (Q8, 127 << 8 = 32512: ~Q15, .99 of the room) */
    uint32_t x;
    for (i = 0; i < (int32_t)n; i++) {
        int32_t a = in[i] < 0 ? -in[i] : in[i];
        if (a > pk)
            pk = a;
    }
    pk = clamp(pk, 0, 1 << 24);
    bloom.env += pk > bloom.env ? (pk - bloom.env) >> 3 : -((bloom.env - pk) * 3 >> 9);   /* up in ~5 ms, down in ~0.13 s */
    if (bloom.hit) {
        bloom.hit = 0;
        bloom.duck = 1 << 24;
    }
    bloom.duck -= bloom.duck >> 9;                       /* ~0.4 s */
    /* gain = (5000 / level) ^ (6 / 7), at most x 8: in Q8 octaves (linear between the powers of 2: within 0.5 dB) */
    x = (uint32_t)bloom.env + 1u;
    l2 = 31 - __builtin_clz(x);
    l2 = (l2 << 8) + (int32_t)(l2 > 8 ? (x >> (l2 - 8)) & 255u : (x << (8 - l2)) & 255u);
    g = (3145 - l2) * 6 / 7;                             /* (3145: log2 of 5000) */
    g = clamp(g, -1280, 768);
    g += 1280;                                           /* (five octaves up, so the shift is never negative) */
    g = ((256 + (g & 255)) << (g >> 8)) >> 1;            /* 2 ^ g, Q12: 4096 = 1 (256 << 5 >> 1) */
    g -= (int32_t)(((int64_t)g * bloom.duck >> 24) * 30147 >> 15);   /* a note: down to 8 % */
    g = 4096 + (int32_t)((int64_t)(g - 4096) * wet >> 15);
    dg = (g - bloom.g) / (int32_t)n;
    for (i = 0; i < (int32_t)n; i++) {
        bloom.g += dg;
        out[i] += (int32_t)((int64_t)in[i] * bloom.g >> 12);
    }
    bloom.g = g;
}
