"""Generate the embedded Dragonbox cache binary from its textual fallback."""

from __future__ import annotations

import re
import struct
from pathlib import Path


EXPECTED_ENTRIES = 619
FALLBACK = (
    Path(__file__).resolve().parent.parent
    / "include"
    / "pltxt2htm"
    / "format"
    / "impl"
    / "dragonbox_cache_fallback.hh"
)
OUTPUT = FALLBACK.with_name("dragonbox_cache.bin")


def main() -> None:
    """Write each cache entry as little-endian low and high 64-bit limbs."""
    entries = [
        (int(high, 16), int(low, 16))
        for high, low in re.findall(
            r"dragonbox_cache_entry\(0x([0-9a-fA-F]+)ull, 0x([0-9a-fA-F]+)ull\)",
            FALLBACK.read_text(encoding="utf-8"),
        )
    ]
    if len(entries) != EXPECTED_ENTRIES:
        raise RuntimeError(
            f"expected {EXPECTED_ENTRIES} cache entries, found {len(entries)}"
        )
    blob = b"".join(struct.pack("<QQ", low, high) for high, low in entries)
    if not OUTPUT.exists() or OUTPUT.read_bytes() != blob:
        OUTPUT.write_bytes(blob)


if __name__ == "__main__":
    main()
