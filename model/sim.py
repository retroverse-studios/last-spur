"""Run 500+ automated Last Spur games and report M1 balance & completion metrics.

    python3 -m model.sim                     # 500 story seeds + 100 free-roam seeds
    python3 -m model.sim --story 500 --free 100
    python3 -m model.sim --trace 42          # single story game, turn by turn
"""
import argparse
import statistics
from . import basin as B
from . import game as GM
from . import riders


def summarize(title, games, show_ending=True):
    days = [g.day for g in games]
    cash = [g.cash for g in games]
    ranks = [g.rank for g in games]
    collapses = sum(g.stats["collapses"] for g in games)
    showdowns = sum(g.stats["showdowns"] for g in games)
    won = sum(g.stats["showdowns_won"] for g in games)
    contracts = [g.stats["contracts_done"] for g in games]
    charted = [len(g.charted) for g in games]

    print(f"\n=== {title} ({len(games)} seeds) ===")
    if show_ending:
        done = sum(1 for g in games if g.ending is not None)
        splice = sum(1 for g in games if g.ending == "SPLICE")
        pull = sum(1 for g in games if g.ending == "PULL")
        print(f"  Completed:  {done}/{len(games)} (SPLICE={splice}, PULL={pull})")
    print(f"  Days:       min={min(days)} median={statistics.median(days):.0f} max={max(days)}")
    print(f"  Cash:       min=${min(cash)} median=${statistics.median(cash):.0f} max=${max(cash)}")
    print(f"  Contracts:  min={min(contracts)} median={statistics.median(contracts):.0f} max={max(contracts)}")
    print(f"  Rank:       median={GM.RANK_NAMES[int(statistics.median(ranks))]} (max={GM.RANK_NAMES[max(ranks)]})")
    print(f"  Charted:    median={statistics.median(charted):.0f}/256 sectors")
    print(f"  Showdowns:  {won}/{showdowns} won ({(100*won/showdowns) if showdowns else 0:.1f}%), collapses={collapses}")
    if not show_ending:
        cuts = sum(g.stats["wires_cut"] for g in games)
        mends = sum(g.stats["wires_mended"] for g in games)
        wits = sum(g.stats["witnesses_spawned"] for g in games)
        deliv = sum(g.stats["witnesses_delivered"] for g in games)
        sides = [bin(g.sides_done).count("1") for g in games]
        print(f"  Wire/Law:   wires_cut={cuts} wires_mended={mends} witnesses={wits} delivered={deliv}")
        print(f"  Side work:  median={statistics.median(sides):.0f}/5 side stories finished")


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--story", type=int, default=500)
    ap.add_argument("--free", type=int, default=100)
    ap.add_argument("--trace", type=int, default=None)
    a = ap.parse_args()

    if a.trace is not None:
        g = riders.play_story(a.trace, ending="PULL", trace=True)
        for line in g.log:
            print(line)
        print(f"\nResult: ending={g.ending} day={g.day} cash=${g.cash} rank={GM.RANK_NAMES[g.rank]} "
              f"horse={g.horse} canteen={g.canteen} charted={len(g.charted)}/256")
        return

    story_games = [
        riders.play_story(1000 + i, ending="SPLICE" if (i & 1) else "PULL")
        for i in range(a.story)
    ]
    free_games = [
        riders.play_freeroam(2000 + i)
        for i in range(a.free)
    ]
    summarize("StoryRider — The Ghost Dispatch", story_games, show_ending=True)
    summarize("FreeRoamRider — Bounties, Wire & Side Stories", free_games, show_ending=False)


if __name__ == "__main__":
    main()
