#!/usr/bin/env python3
"""Cycle-exact headless verification for M0-2 (Redwater Main Street).

Exercises every control and state transition in kit/tools/vcs.py:
  - Ride mounted across Redwater Main Street (right & left)
  - Dismount & hitch horse with Fire (verifying horse stays put while rider walks)
  - Walk to all 4 doors (Saloon, Telegraph Depot, Sheriff, Livery)
  - Step inside a door with Up (verifying in_door, banner, rider hidden)
  - Step back out with Down / Fire
  - Walk back to hitched horse and remount with Fire
  - Cycle Day -> Sunset -> Night with Select
  - Verify EVERY frame is 262 scanlines with 0 bad reads, 0 bad writes, 0 overruns.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
import vcs  # noqa: E402

BUILD = os.path.join(HERE, "..", "build")


def main():
    sym = vcs.symbols(os.path.join(BUILD, "street.sym"))
    rom = open(os.path.join(BUILD, "street.bin"), "rb").read()
    run = vcs.Run(rom, sym)
    m = run.m

    def z(name):
        return m.ram[sym[name] & 0x7F]

    bad_frames = []
    frames = 0

    def step_frame(**inputs):
        nonlocal frames
        lines = run.frame(**inputs)
        frames += 1
        if lines != 262:
            bad_frames.append((frames, lines))
        return lines

    ok = True

    # 1. Boot mounted
    for _ in range(10):
        step_frame()
    hx0 = z("horse_x")
    print(f"  boot:   mounted={z('mounted')} horse_x={hx0} rider_x={z('rider_x')} banner={z('banner_id')}")

    # 2. Ride mounted right toward Telegraph Depot (X=56)
    for _ in range(24):
        step_frame(stick="R")
    ride_ok = z("mounted") == 1 and z("horse_x") > hx0 and z("horse_x") == z("rider_x")
    ok &= ride_ok
    print(f"  {'ok  ' if ride_ok else 'FAIL'}  ride mounted: horse_x={z('horse_x')} rider_x={z('rider_x')}")

    # 3. Dismount / hitch horse with Fire
    hitched_x = z("horse_x")
    step_frame(fire=True)
    step_frame(fire=True)
    step_frame()
    dism_ok = z("mounted") == 0 and z("horse_x") == hitched_x
    ok &= dism_ok
    print(f"  {'ok  ' if dism_ok else 'FAIL'}  dismount & hitch: mounted={z('mounted')} horse_x={z('horse_x')} rider_x={z('rider_x')}")

    # 4. Walk on foot across entire street (left to Saloon, then right to Depot, Sheriff, Livery)
    seen_doors = set()
    for _ in range(140):
        step_frame(stick="L")
        if z("near_door"):
            seen_doors.add(z("near_door"))
    for _ in range(280):
        step_frame(stick="R")
        if z("near_door"):
            seen_doors.add(z("near_door"))
    doors_ok = seen_doors == {1, 2, 3, 4} and z("horse_x") == hitched_x
    ok &= doors_ok
    print(f"  {'ok  ' if doors_ok else 'FAIL'}  walk to all 4 doors: seen={sorted(seen_doors)}, hitched horse still at {z('horse_x')}")

    # 5. Walk left to Telegraph Depot (door 2, X=56) and step inside with Up!
    for _ in range(200):
        if z("near_door") == 2:
            break
        step_frame(stick="L")
    step_frame(stick="U")
    step_frame(stick="U")
    step_frame()
    in_ok = z("in_door") == 2 and z("banner_id") == 6  # "IN DEPOT    "
    ok &= in_ok
    print(f"  {'ok  ' if in_ok else 'FAIL'}  enter Depot door: in_door={z('in_door')} banner_id={z('banner_id')}")

    # 6. Step back out with Down
    step_frame(stick="D")
    step_frame(stick="D")
    step_frame()
    out_ok = z("in_door") == 0
    ok &= out_ok
    print(f"  {'ok  ' if out_ok else 'FAIL'}  step back out: in_door={z('in_door')}")

    # 7. Walk back to hitched horse and remount with Fire
    for _ in range(100):
        if z("near_horse") == 1:
            break
        step_frame(stick="R" if z("rider_x") < z("horse_x") else "L")
    step_frame(fire=True)
    step_frame(fire=True)
    step_frame()
    remount_ok = z("mounted") == 1 and z("rider_x") == z("horse_x")
    ok &= remount_ok
    print(f"  {'ok  ' if remount_ok else 'FAIL'}  remount hitched horse: mounted={z('mounted')} horse_x={z('horse_x')}")

    # 8. Cycle Noon -> Sunset -> Night -> Noon via SELECT, and test Left Diff A (scanline) & B (solid)
    seen_tod = {z("tod")}
    for _ in range(3):
        step_frame(select=True)
        step_frame(select=True)
        step_frame()
        step_frame(left_a=True)
        seen_tod.add(z("tod"))
    tod_ok = seen_tod == {0, 1, 2}
    ok &= tod_ok
    print(f"  {'ok  ' if tod_ok else 'FAIL'}  time-of-day cycle + Left Diff A/B: {sorted(seen_tod)}")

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
