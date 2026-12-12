"""16-bit Galois shift register, exact to the 6507 (Pitfall! / Long Haul pattern).

One 16-bit LFSR (taps $B400, 65,535 non-zero states) drives:
  1. The 16x16 Cinder Basin: sector s (y*16 + x) is 8*(s+1) steps from seed,
     and every step is invertible via back(s) so walking costs O(1) in 6507 RAM.
  2. Deterministic world mixing: mix(*vals) stirs seed, sector, and day so
     contracts, prices, and encounters require zero RAM until changed.
  3. The gameplay Coin: stepped 8 times per draw.
"""

from functools import lru_cache

TAPS = 0xB400
START = 0xACE1


def step(s):
    return (s >> 1) ^ (TAPS if s & 1 else 0)


def back(s):
    if s & 0x8000:
        return ((s ^ TAPS) << 1 | 1) & 0xFFFF
    return (s << 1) & 0xFFFF


@lru_cache(maxsize=8192)
def sector_state(seed, idx):
    """Two bytes for sector idx (0..255): 8 * (idx + 1) steps from seed."""
    s = (seed & 0xFFFF) or START
    for _ in range(8 * (idx + 1)):
        s = step(s)
    return s


def mix(*vals):
    """Deterministic 16-bit hash from small integer inputs (6507-friendly)."""
    s = START
    for v in vals:
        for byte in (v & 0xFF, (v >> 8) & 0xFF):
            s ^= byte
            for _ in range(8):
                s = step(s)
            s = s or START
    return s


class Coin:
    def __init__(self, seed):
        self.s = (seed & 0xFFFF) or START

    def rand8(self):
        for _ in range(8):
            self.s = step(self.s)
        return self.s & 0xFF

    def below(self, n):
        """0..n-1 from a byte: (byte * n) >> 8, no 6507 division."""
        return (self.rand8() * n) >> 8

    def chance(self, k):
        """True k times in 256."""
        return self.rand8() < k
