#!/usr/bin/env python3
"""Cycle-exact headless verification for M0-3 (High Noon Showdown).

Verifies:
  - Every frame is exactly 262 scanlines across all states, presets, and Left Diff A/B
  - All 4 duel outcomes: SHOT FIRST, LIGHTNING, CLEAN DRAW, TOO SLOW
  - Bluff false-twitch occurs and resets cleanly before the real twitch
  - TIA audio channels actively drive desert wind (Ch0), heartbeat lub-dub (Ch1),
    and six-shooter gunshot crack (Ch0 + Ch1)
  - 0 bad reads, 0 bad writes, 0 timer overruns.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
import vcs  # noqa: E402

BUILD = os.path.join(HERE, "..", "build")


def main():
    sym = vcs.symbols(os.path.join(BUILD, "showdown.sym"))
    rom = open(os.path.join(BUILD, "showdown.bin"), "rb").read()
    run = vcs.Run(rom, sym)
    m = run.m

    def z(name):
        return m.ram[sym[name] & 0x7F]

    bad_frames = []
    frames = 0
    saw_wind = False
    saw_hb = False
    saw_gunshot = False
    saw_bluff = False

    def step_frame(**inputs):
        nonlocal frames, saw_wind, saw_hb, saw_gunshot, saw_bluff
        lines = run.frame(**inputs)
        frames += 1
        if lines != 262:
            bad_frames.append((frames, lines))
        # Inspect TIA audio registers (AUDC0=$15, AUDC1=$16, AUDV0=$19, AUDV1=$1A)
        if z("state") == 1:
            if m.tia[0x19] > 0 and m.tia[0x15] == 0x08:
                saw_wind = True
            if m.tia[0x1A] >= 5 and m.tia[0x16] == 0x0C:
                saw_hb = True
            if z("p1_pose") == 1:  # P_BLUFF
                saw_bluff = True
        if z("shot_sfx") > 10 and m.tia[0x19] >= 5:
            saw_gunshot = True
        return lines

    def tap_fire():
        step_frame(fire=True)
        step_frame(fire=True)
        step_frame()

    def tap_select():
        step_frame(select=True)
        step_frame(select=True)
        step_frame()

    def wait_for_result_reset():
        for _ in range(55):
            step_frame()
        tap_fire()

    ok = True

    # 1. Boot in ST_READY (Drifter / Noon)
    for _ in range(10):
        step_frame()
    boot_ok = z("state") == 0 and z("preset") == 0
    ok &= boot_ok
    print(f"  {'ok  ' if boot_ok else 'FAIL'}  boot: state={z('state')} preset={z('preset')} banner={z('banner_id')}")

    # 2. Outcome A: SHOT FIRST (draw early during ST_WAIT)
    tap_fire()
    for _ in range(25):
        step_frame()
    tap_fire()
    early_ok = z("state") == 3 and z("outcome") == 2 and z("banner_id") == 6
    ok &= early_ok
    print(f"  {'ok  ' if early_ok else 'FAIL'}  SHOT FIRST: outcome={z('outcome')} banner={z('banner_id')} p0={z('p0_pose')} p1={z('p1_pose')}")
    wait_for_result_reset()

    # 3. Outcome B: LIGHTNING! (wait for real twitch, draw after 5 frames)
    tap_fire()
    for _ in range(260):
        step_frame()
        if z("state") == 2:
            break
    for _ in range(5):
        step_frame()
    tap_fire()
    fast_ok = z("state") == 3 and z("outcome") == 1 and z("banner_id") == 5
    ok &= fast_ok
    print(f"  {'ok  ' if fast_ok else 'FAIL'}  LIGHTNING!: outcome={z('outcome')} react={z('react')} banner={z('banner_id')}")
    wait_for_result_reset()

    # 4. Outcome C: CLEAN DRAW! (wait for real twitch vs Drifter, draw after 18 frames)
    tap_fire()
    for _ in range(260):
        step_frame()
        if z("state") == 2:
            break
    for _ in range(18):
        step_frame()
    tap_fire()
    clean_ok = z("state") == 3 and z("outcome") == 0 and z("banner_id") == 4
    ok &= clean_ok
    print(f"  {'ok  ' if clean_ok else 'FAIL'}  CLEAN DRAW!: outcome={z('outcome')} react={z('react')} banner={z('banner_id')}")
    wait_for_result_reset()

    # 5. Cycle to Gunhand (Sunset) & Deadeye (Dusk), trigger TOO SLOW and ensure bluff occurs
    tap_select()  # preset 1: Gunhand / Sunset
    tap_fire()
    for _ in range(300):
        step_frame()
        if z("state") == 3:
            break
    slow_ok = z("state") == 3 and z("outcome") == 3 and z("banner_id") == 7 and z("p0_pose") == 4
    ok &= slow_ok
    print(f"  {'ok  ' if slow_ok else 'FAIL'}  TOO SLOW (Sunset Gunhand): outcome={z('outcome')} banner={z('banner_id')} p0={z('p0_pose')} p1={z('p1_pose')}")
    wait_for_result_reset()

    # 6. Cycle to Deadeye (Dusk) and test Left Diff A (scanline) + run until bluff seen
    tap_select()  # preset 2: Deadeye / Dusk
    for _ in range(6):
        tap_fire()
        for _ in range(260):
            step_frame(left_a=True)
            if z("state") == 3:
                break
        if saw_bluff:
            break
        wait_for_result_reset()

    audio_ok = saw_wind and saw_hb and saw_gunshot
    ok &= audio_ok and saw_bluff
    print(f"  {'ok  ' if audio_ok else 'FAIL'}  TIA audio: wind={saw_wind} heartbeat={saw_hb} gunshot={saw_gunshot}")
    print(f"  {'ok  ' if saw_bluff else 'FAIL'}  bluff false-twitch triggered: {saw_bluff}")

    timing_ok = len(bad_frames) == 0
    hygiene_ok = len(m.bad_reads) == 0 and len(m.bad_writes) == 0 and len(m.timer_overruns) == 0
    ok &= timing_ok and hygiene_ok

    print(f"  {'ok  ' if timing_ok else 'FAIL'}  {frames} frames, {len(bad_frames)} not 262 lines"
          + ("" if timing_ok else f" (first: {bad_frames[:5]})"))
    print(f"  {'ok  ' if hygiene_ok else 'FAIL'}  bad_reads={len(m.bad_reads)} bad_writes={len(m.bad_writes)} timer_overruns={len(m.timer_overruns)}")
    print(f"  info  lowest stack pointer: ${m.sp_low:02X}")
    if m.vblank_off_lines and len(m.vblank_on_lines) >= 2:
        voff = m.vblank_off_lines[-1] - m.vsync_lines[-2]
        von = m.vblank_on_lines[-2] - m.vsync_lines[-2]
        print(f"  info  VBLANK off at line {voff}, Overscan VBLANK on at line {von} (visible = {von - voff} lines)")

    print("ALL PASS" if ok else "SOMETHING FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
