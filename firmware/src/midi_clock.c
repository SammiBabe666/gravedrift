/* SPDX-License-Identifier: GPL-3.0-only
 * Adapted from MIDI clock contributions by ChanceTheMaker and keremimo (2026).
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Audio ISR state. Input timestamps keep USB/TRS jitter outside the render loop. */
static struct {
    uint32_t pos, rendered, last_ms, start_ms, rem, interval_ms;
    uint32_t pulse_samples, interp_q8, tempo_ms;
    uint8_t mode, have_pulse, tempo_valid, tempo_n;
    uint8_t own;                                   /* GRAVEDRIFT 4.1.1: PLAY here with no clock coming: on our own tempo
                                                    * until the first clock, Start or Continue */
    uint8_t show_n;                                /* the BPM shown: clocks since show_ms (midi_clock_show) */
    uint32_t show_ms;
} midi_clock;

/* GRAVEDRIFT 4.1.1: the BPM shown while a master's clock runs. A quarter of a beat is 125 ms at 120 BPM, and 1 ms of jitter
 * there is a whole BPM, so the number flickered. Now: two beats and a second or more measured, and the number moves only when they are 0.8 BPM
 * or more away from it; a jump of the tempo (over 6 % in a quarter beat, dt) shows at once. The timing itself is as before */
static void midi_clock_show(uint32_t ms, uint32_t dt)
{
    uint32_t shown = (uint32_t)song.g[G_BPM] * 10u, now10, d;
    if (dt) {
        now10 = (150000u + dt / 2u) / dt;
        d = now10 > shown ? now10 - shown : shown - now10;
        if (d * 100u <= shown * 6u)
            return;
    } else {
        dt = ms - midi_clock.show_ms;              /* show_n clocks */
        if (!dt)
            return;
        now10 = (midi_clock.show_n * 25000u + dt / 2u) / dt;
        d = now10 > shown ? now10 - shown : shown - now10;
        if (d < 8u)
            return;
    }
    song.g[G_BPM] = (int16_t)clamp((int32_t)((now10 + 5u) / 10u), 40, 240);
}

static __attribute__((noinline)) void midi_clock_transport(uint32_t status, uint32_t ms)
{
    midi_clock.own = 0;
    if (status == 0xFAu) {                         /* Start: step zero */
        midi_clock.pos = midi_clock.rendered = midi_clock.rem = 0;
        midi_clock.have_pulse = midi_clock.tempo_valid = 0;
        midi_clock.interval_ms = 0;
        midi_clock.start_ms = ms;
        seq_start();
    } else if (status == 0xFBu) {                  /* Continue: preserve the step */
        midi_clock.pos = midi_clock.rendered;
        midi_clock.rem = 0;
        midi_clock.have_pulse = midi_clock.tempo_valid = 0;
        midi_clock.interval_ms = 0;
        midi_clock.start_ms = ms;
        if (!song.playing)
            motion_begin();
        song.playing = 1;
    } else if (status == 0xFCu) {
        seq_stop();
    }
}

static __attribute__((noinline)) void midi_clock_pulse(uint32_t ms)
{
    uint32_t q;
    if (midi_clock.own) {                          /* the master's clock is here: follow it from where we are */
        midi_clock.own = 0;
        midi_clock.pos = midi_clock.rendered;
        midi_clock.rem = midi_clock.interval_ms = 0;
        midi_clock.have_pulse = midi_clock.tempo_valid = 0;
    }
    if (!midi_clock.tempo_valid) {
        midi_clock.tempo_valid = 1;
        midi_clock.tempo_ms = midi_clock.show_ms = ms;
        midi_clock.tempo_n = midi_clock.show_n = 0;
    } else if (++midi_clock.tempo_n == 6u) {
        uint32_t dt = ms - midi_clock.tempo_ms;
        midi_clock.tempo_ms = ms;
        midi_clock.tempo_n = 0;
        /* Six clocks are a quarter of a beat. Reject gaps and corrupt bursts. */
        if (dt >= 62u && dt <= 375u) {
            uint32_t old_beat = beat_samples(), new_beat = (uint32_t)FS * dt / 250u;
            if (song.playing && new_beat != old_beat) {
                uint32_t i, ratio = (new_beat << 12) / old_beat;
                /* Preserve each track's fractional step phase when the master
                 * changes tempo. The next pulse then lands on its new boundary. */
                for (i = 0; i < NTRK; i++) {
                    if (trk[i].seq_pos < (uint32_t)FS * 2u)
                        trk[i].seq_pos = (uint32_t)(((uint64_t)trk[i].seq_pos * ratio + 2048u) >> 12);
                    if (se_plays(&trk[i]) && sh.pos[i] < (uint32_t)FS * 2u)   /* (4.5: its own steps, going by) */
                        sh.pos[i] = (uint32_t)(((uint64_t)sh.pos[i] * ratio + 2048u) >> 12);
                    if (trk[i].seq_off)
                        trk[i].seq_off = (uint32_t)(((uint64_t)trk[i].seq_off * ratio + 2048u) >> 12);
                    if (trk[i].nd_late)            /* (NUDGE: the latched plays, seq_pos + 1, with the step) */
                        trk[i].nd_late = (uint32_t)(((uint64_t)(trk[i].nd_late - 1u) * ratio + 2048u) >> 12) + 1u;
                    if (trk[i].nd_early)
                        trk[i].nd_early = (uint32_t)(((uint64_t)(trk[i].nd_early - 1u) * ratio + 2048u) >> 12) + 1u;
                }
                if (clk_pos < (uint32_t)FS * 2u)   /* (the metronome's beat as the steps) */
                    clk_pos = (uint32_t)(((uint64_t)clk_pos * ratio + 2048u) >> 12);
            }
            midi_beat_samples = new_beat;
            midi_clock_show(ms, dt);
            midi_clock.show_n += 6u;
            if (midi_clock.show_n >= 48u && ms - midi_clock.show_ms >= 1000u) {
                midi_clock_show(ms, 0);
                midi_clock.show_n = 0;
                midi_clock.show_ms = ms;
            }
        } else {                                   /* (a gap: measured afresh) */
            midi_clock.show_n = 0;
            midi_clock.show_ms = ms;
        }
    }
    if (song.playing) {
        if (midi_clock.have_pulse) {
            uint32_t interval = ms - midi_clock.last_ms;
            if (interval >= 8u && interval <= 80u)
                midi_clock.interval_ms = interval;
            q = beat_samples() + midi_clock.rem;
            midi_clock.pos += q / 24u;
            midi_clock.rem = q % 24u;
        }
        midi_clock.have_pulse = 1;
    }
    midi_clock.pulse_samples = beat_samples() / 24u;
    if (!midi_clock.interval_ms)
        midi_clock.interval_ms = beat_samples() * 1000u / ((uint32_t)FS * 24u);
    midi_clock.interp_q8 = midi_clock.pulse_samples * 256u / midi_clock.interval_ms;
    midi_clock.last_ms = ms;
}

static uint32_t midi_clock_advance(uint32_t now)
{
    uint32_t target, elapsed, offset, n;
    if (!midi_clock.have_pulse)
        return 0;
    elapsed = now - midi_clock.last_ms;
    /* Interpolate to the next pulse, never across it before it arrives. */
    if (elapsed > midi_clock.interval_ms)
        elapsed = midi_clock.interval_ms;
    offset = elapsed * midi_clock.interp_q8 >> 8;
    if (offset >= midi_clock.pulse_samples)
        offset = midi_clock.pulse_samples - 1u;
    target = midi_clock.pos + offset;
    n = (int32_t)(target - midi_clock.rendered) > 0 ? target - midi_clock.rendered : 0u;
    if (n > (uint32_t)FS / 8u)
        n = (uint32_t)FS / 8u;
    midi_clock.rendered += n;
    return n;
}

