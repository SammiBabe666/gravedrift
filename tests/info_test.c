/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.5.2: MENU > SYSTEM > INFO: the version, the memory chip, and why the last run ended (main.c last_stop) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#define FM1_CRASH_MAGIC 0x43525348u
static struct { uint32_t magic, count, vec, pc, rets, uptime_ms; } fm1_crash;
static struct { uint8_t p3_rst; } fm1_boot;
#define felucca_dbg hang
static struct { uint32_t prev_stage, prev_page, prev_home; } hang = {7, 21, 2};
#include "../build/host/last_stop.h"                     /* (run_tests.sh: cut from main.c) */
static uint32_t stop_of(uint32_t p3, uint32_t magic, uint32_t count)
{
    memset(&diag, 0, sizeof diag); fm1_boot.p3_rst = (uint8_t)p3; fm1_crash.magic = magic; fm1_crash.count = count;
    fm1_crash.vec = 1; fm1_crash.pc = 0x01C0A3B4; fm1_crash.rets = 0x01C01234; fm1_crash.uptime_ms = 720000;
    last_stop(); return diag.stop;
}
int main(void)
{
    int bad = 0; char b[20] = "X"; uint32_t i, blank = 0, full = 0;
    ui_power_on(); go_home(); frame();
    bad += check("switched on: NORMAL, whatever the memory holds", stop_of(1, FM1_CRASH_MAGIC, 3) == 0);
    bad += check("no crash yet, or noise: NORMAL", stop_of(0x40, 0, 0) == 0 && stop_of(0x40, 123, 9) == 0);
    bad += check("a hang: FROZE, where it was", stop_of(4, 0, 0) == 2 && diag.vec == 7 && diag.pc == 21 && stop_of(5, 0, 0) == 2);
    bad += check("a crash: CRASH, its place and time", stop_of(0x40, FM1_CRASH_MAGIC, 1) == 1 && diag.vec == 1 && diag.pc == 0x01C0A3B4 && diag.sec == 720 && stop_of(0x41, FM1_CRASH_MAGIC, 1) == 1);
    info_hex(b, 0xB36014, 6); info_add(b, "!"); bad += check("the chip's id", str_eq(b, "XB36014!"));
    for (i = 0; i < 2u; i++) {                         /* under the rows: two lines after a crash, nothing otherwise */
        uint32_t k, n = 0; diag.stop = (uint8_t)i; ui.menu = 3; ui.menu_sel = MI_INFO; ui.force = 1; draw_menu();
        for (k = 174u * 240u; k < 205u * 240u; k++) n += host_screen[k] != host_screen[239u * 240u];
        if (i) full = n; else blank = n;
    }
    bad += check("the crash's two lines are on the page, and only then", !blank && full > 200u);
    printf(bad ? "INFO TEST FAILED\n" : "info: all ok\n");
    return bad != 0;
}
