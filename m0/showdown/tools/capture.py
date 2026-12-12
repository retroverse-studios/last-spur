#!/usr/bin/env python3
"""Cycle-accurate NTSC TIA renderer & GIF/PNG capture for M0-3 (High Noon Showdown).

Produces:
  - build/shot_standoff_noon.png   High Noon standoff vs Drifter ("HOLD STEADY")
  - build/shot_twitch_sunset.png   Sunset canyon: opponent's real TWITCH tell!
  - build/shot_draw_fire.png       Mid-draw bullet streak & muzzle flash!
  - build/shot_dusk_result.png     Deep Dusk result ("CLEAN DRAW!" / "TOO SLOW...")
  - showdown.gif                   Animated showdown sequence
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "street", "tools"))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
import vcs  # noqa: E402
from capture import TiaRenderer  # noqa: E402

BUILD = os.path.join(HERE, "..", "build")
ROOT = os.path.join(HERE, "..")


def main():
    sym = vcs.symbols(os.path.join(BUILD, "showdown.sym"))
    rom = open(os.path.join(BUILD, "showdown.bin"), "rb").read()
    run = vcs.Run(rom, sym)
    tia = TiaRenderer(run.m)
    z = lambda n: run.m.ram[sym[n] & 0x7F]

    gif_frames = []

    def step(n=1, record_every=0, **inputs):
        last = None
        for i in range(n):
            if record_every and (i % record_every == 0):
                last = tia.capture_frame(run, **inputs)
                gif_frames.append(last)
            else:
                run.frame(**inputs)
        return last

    # 1. High Noon standoff vs Drifter
    step(10, record_every=5)
    step(2, fire=True)
    step(1)
    step(30, record_every=6)
    shot_noon = tia.capture_frame(run)
    shot_noon.save(os.path.join(BUILD, "shot_standoff_noon.png"))
    gif_frames.append(shot_noon)
    print(f"saved shot_standoff_noon.png (state={z('state')} preset={z('preset')})")

    # Wait for real twitch, draw quickly, capture mid-bullet flash & result!
    for _ in range(240):
        step(1)
        if z("state") == 2:
            break
    gif_frames.extend([tia.capture_frame(run)] * 3)
    step(6)
    step(2, fire=True)
    step(2)  # mid-bullet flight!
    shot_fire = tia.capture_frame(run)
    shot_fire.save(os.path.join(BUILD, "shot_draw_fire.png"))
    gif_frames.extend([shot_fire] * 3)
    step(20, record_every=4)
    print(f"saved shot_draw_fire.png (outcome={z('outcome')} bx={z('bullet_x')})")

    # 2. Switch to Sunset Canyon (Gunhand), capture the opponent's REAL TWITCH tell!
    step(2, select=True)
    step(2)
    step(2, fire=True)
    step(1)
    for i in range(250):
        if i % 14 == 0:
            gif_frames.append(tia.capture_frame(run))
        else:
            step(1)
        if z("state") == 2:
            break
    shot_tw = tia.capture_frame(run)
    shot_tw.save(os.path.join(BUILD, "shot_twitch_sunset.png"))
    gif_frames.extend([shot_tw] * 5)
    print(f"saved shot_twitch_sunset.png (state={z('state')} p1_pose={z('p1_pose')})")

    # Draw cleanly on Sunset Gunhand
    step(2, fire=True)
    step(24, record_every=4)

    # 3. Switch to Deep Dusk (Deadeye), let Deadeye win -> TOO SLOW...
    step(2, select=True)
    step(2)
    step(2, fire=True)
    step(1)
    for _ in range(280):
        step(1)
        if z("state") == 3:
            break
    step(15)
    shot_dusk = tia.capture_frame(run)
    shot_dusk.save(os.path.join(BUILD, "shot_dusk_result.png"))
    gif_frames.extend([shot_dusk] * 6)
    print(f"saved shot_dusk_result.png (preset={z('preset')} outcome={z('outcome')} banner={z('banner_id')})")

    gif_path = os.path.join(ROOT, "showdown.gif")
    gif_frames[0].save(
        gif_path,
        save_all=True,
        append_images=gif_frames[1:],
        duration=90,
        loop=0,
        optimize=True,
    )
    print(f"saved {gif_path} ({len(gif_frames)} frames)")


if __name__ == "__main__":
    main()
