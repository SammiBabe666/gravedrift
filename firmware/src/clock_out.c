/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.2: MENU > MIDI > CLOCK OUT (OFF at first). ON: the tempo goes out over USB MIDI, 24 clocks a beat, with
 * Start, Continue and Stop, so a recorder or a computer follows the FM-1. The audio ISR, seq.c events_block.
 * CLK INT: our own BPM, playing or stopped (a follower knows the tempo before PLAY). CLK TRS: the clocks of the machine
 * on the TRS input, passed on as they come; while none come and we play on our own (4.1.1), ours. CLK USB: nothing, for the
 * clock would go back to where it comes from.
 * A clock is dropped, not queued, when the host does not take them: a note must still find room, and a clock is no use late */
static volatile uint8_t clk_out;                       /* (ui_input copies the setting every pass) */
static struct { uint32_t acc; uint8_t play; } cko;     /* samples x 24; what the follower was told last */
static void cko_send(uint32_t status)
{
    if (status != 0xF8u || mo_w - mo_r < 16u)
        midi_out_event(0x0Fu | status << 8);
}
/* what the transport does now, told once: from the top Start, going on Continue, else Stop */
static __attribute__((noinline)) void cko_transport(void)
{
    if (song.playing && (cko_top || !cko.play)) {
        cko_send(cko_top ? 0xFAu : 0xFBu);
        cko.acc = beat_samples();                      /* (the first clock right after it) */
    } else if (!song.playing && cko.play)
        cko_send(0xFCu);
    cko_top = 0;
    cko.play = song.playing != 0;
}
static __attribute__((noinline)) void cko_pass(uint32_t status, uint32_t mode)
{
    if (!clk_out || mode != 2u)
        return;
    cko_transport();
    if (status == 0xF8u)
        cko_send(0xF8u);
}
static __attribute__((noinline)) void cko_block(uint32_t n, uint32_t mode)
{
    uint32_t b;
    if (!clk_out || mode == 1u) {
        if (cko.play)
            cko_send(0xFCu);                           /* (switched off while playing: the follower stops) */
        cko.play = cko_top = 0;
        return;
    }
    cko_transport();
    if (mode && !(midi_clock.own && song.playing))
        return;
    b = beat_samples();
    cko.acc += n * 24u;
    if (cko.acc >= b) {                                /* (a block is far shorter than a clock) */
        cko.acc -= b;
        cko.acc = cko.acc < b ? cko.acc : 0u;
        cko_send(0xF8u);
    }
}
