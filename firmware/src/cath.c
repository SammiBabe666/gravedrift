/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.3.1: the cathedral. Pointed arches, columns and the rose window, drawn (no pictures), in the palette's own
 * colours. The rose is behind HOME's scope and the pages with a curve; its 16 panes are the 16 steps of the selected track:
 * a note's is coloured, an empty step's dark, the one that plays lit. The pages with small notes, names and numbers have
 * none. */

/* how high an arch (half width a, height h) stands over its springing line at x from its middle; 0 outside */
static int32_t ca_top(int32_t x, int32_t a, int32_t h)
{
    int32_t r;
    if (x < 0)
        x = -x;
    if (x >= a)
        return 0;
    if (h < a)                                          /* a wide, low one */
        return h * (int32_t)isqrt32((uint32_t)((a - x) * 1024 / a)) / 32;
    r = (a * a + h * h) / (2 * a);                      /* two arcs */
    x += r - a;
    return x < r ? (int32_t)isqrt32((uint32_t)(r * r - x * x)) : 0;
}
/* the arch's edge at column i of w: rows from the top of its h: *a .. *b (joined with the column before) */
static int32_t ca_edge(int32_t i, int32_t w, int32_t h, int32_t was, int32_t *b)
{
    int32_t t = h - ca_top(2 * i < w ? i - w / 2 : i - (w - 1) / 2, w / 2, h);
    *b = t > was ? t : was;
    return t;
}
/* a window: the arch's head hh of its h rows; filled, its rim */
static void ca_window(int32_t x, int32_t y, int32_t w, int32_t h, int32_t hh, uint16_t fill, uint16_t rim)
{
    int32_t i, b, t, p = h - 1;
    for (i = 0; i < w; i++) {
        t = ca_edge(i, w, hh, p, &b);
        cv_rect(x + i, y + t, 1, h - t, fill);
        cv_rect(x + i, y + (t < p ? t : p), 1, b - (t < p ? t : p) + 1, rim);
        p = t;
    }
    cv_rect(x + w - 1, y + p, 1, h - p, rim);
    cv_rect(x, y + h - 1, w, 1, rim);
}
static void ca_ring(int32_t cx, int32_t cy, int32_t r, uint16_t rim, const uint16_t *fill)
{
    int32_t y;
    for (y = -r; y <= r; y++) {
        int32_t o = (int32_t)isqrt32((uint32_t)(r * r + r - y * y)), n = r * r - r - y * y;
        n = n < 0 ? -1 : (int32_t)isqrt32((uint32_t)n);
        if (fill && n >= 0)
            cv_rect(cx - n, cy + y, 2 * n + 1, 1, *fill);
        cv_rect(cx - o, cy + y, o - n, 1, rim);
        cv_rect(cx + n + 1, cy + y, o - n, 1, rim);
    }
}
static void ca_column(int32_t x, int32_t y0, int32_t y1)  /* 7 wide: three shafts, its capital, its base */
{
    int32_t i;
    cv_rect(x, y0, 7, y1 - y0, T_BG);
    for (i = 1; i < 6; i += 2)
        cv_rect(x + i, y0, 1, y1 - y0, i == 3 ? T_THEME : T_EDGE);
    cv_rect(x, y0, 7, 2, T_THEME);
    cv_rect(x, y0 + 3, 7, 1, T_THEME);
    cv_rect(x, y1 - 5, 7, 1, T_THEME);
    cv_rect(x, y1 - 2, 7, 2, T_THEME);
}

#define CA_SCOPE 0                                      /* the rose: on a page, */
#define CA_CALM 1                                       /* .. in the menu, behind words (no pane lit), */
#define CA_BOOT 2                                       /* .. at the start: + how many panes from the top are lit, */
static uint32_t ca_page0(const track_t *t) { return song.playing ? t->seq_idx / 16u * 16u : 0u; }   /* to each side */
static void ca_rose(int32_t cx, int32_t cy, int32_t R, uint32_t how)
{
    static const int8_t P[16][2] = {{0, -53}, {20, -49}, {37, -37}, {49, -20}, {53, 0}, {49, 20}, {37, 37}, {20, 49},
                                    {0, 53}, {-20, 49}, {-37, 37}, {-49, 20}, {-53, 0}, {-49, -20}, {-37, -37}, {-20, -49}};
    const track_t *t = TSEL;
    const step_t *st = seq_steps(t);
    uint16_t base = how >= CA_BOOT ? T_BG : T_SURF, ln = ux_mix(base, T_THEME, how >= CA_BOOT ? 45 : how ? 26 : 36), f;
    uint32_t i, pg = ca_page0(t);
    ca_ring(cx, cy, R, ln, 0);
    ca_ring(cx, cy, R - 3, ln, 0);
    for (i = 0; i < 16u; i++) {
        int32_t x = P[i][0] * R / 74, y = P[i][1] * R / 74, pct = 11;
        uint16_t c = i & 1u ? T_THEME : T_ACCENT, rim = ln;
        uint32_t s = pg + i;
        if (how >= CA_BOOT) {
            pct = (i < 8u ? i : 16u - i) < how - CA_BOOT ? 80 : 9;
        } else {
            if (s < (uint32_t)t->p[P_SLEN] && s < NSTEP && st[s].time == ST_NOTE && (drum_track(t) ? st[s].hit : st[s].n))
                pct = how ? 20 : 34;
            if (!how && song.playing && t->seq_idx == s) {
                c = T_ACCENT;
                pct = 54;
                rim = ux_mix(base, c, 66);
            }
            cv_line(cx + x / 4, cy + y / 4, cx + x * 40 / 53, cy + y * 40 / 53, ln);
        }
        f = ux_mix(base, c, pct);
        ca_ring(cx + x, cy + y, 10 * R / 74, rim, &f);
    }
    ca_ring(cx, cy, 41 * R / 74, ln, 0);
    if (how < CA_BOOT) {
        f = ux_mix(base, T_ACCENT, 26);
        ca_ring(cx, cy, 13 * R / 74, ln, &f);
        cv_rect(cx - 1, cy - 4, 3, 9, ln);              /* a small cross */
        cv_rect(cx - 4, cy - 1, 9, 3, ln);
    }
}
static int ca_glass(void)                               /* the pages the rose is on */
{
    uint32_t g = cur_page()->graph;
    return graph_h() > 100u && (ui.home || g == GR_ADSR || g == GR_LFO || g == GR_FX || g == GR_NONE);
}
static uint32_t ca_sig(void) { return steps_hash(TSEL) + (song.playing ? TSEL->seq_idx + 1u : 0u) * 2654435761u; }

/* the MIXER's strip: a tall window, the light in it as high as the track's sound (lit rows) */
static void ca_strip(int32_t w, int32_t h, int32_t lit)
{
    uint16_t ln = ux_mix(T_SURF, T_THEME, 40), gl = ux_mix(T_SURF, T_ACCENT, 16);
    int32_t i, b, t, p = h - 1, hh = w * 3 / 4;
    for (i = 0; i < w; i++) {
        int32_t y;
        t = ca_edge(i, w, hh, p, &b);
        y = h - lit > t ? h - lit : t;
        cv_rect(4 + i, 4 + y, 1, h - y, gl);
        cv_rect(4 + i, 4 + (t < p ? t : p), 1, b - (t < p ? t : p) + 1, ln);
        p = t;
    }
    cv_rect(3 + w, 4 + p, 1, h - p, ln);
}
/* a question (draw_confirm): a doorway, w x h */
static void ca_portal(int32_t w, int32_t h)
{
    int32_t i, b, t, p = 40;
    cv_stone(0, 0, w, h, 0, 0);
    for (i = 0; i < w; i++) {
        int32_t a;
        t = ca_edge(i, w, 40, p, &b);
        a = t < p ? t : p;
        cv_rect(i, 0, 1, t, T_BG);
        cv_rect(i, a, 1, b - a + 1, T_THEME);
        cv_rect(i, a + 3, 1, b - a + 1, T_EDGE);
        p = t;
    }
    ca_column(1, 40, h);
    ca_column(w - 8, 40, h);
    GFX_HOOK_CELL(8, cv_oy, w - 8, h + cv_oy);
}
