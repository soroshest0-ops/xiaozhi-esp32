#!/usr/bin/env python3
"""Reconstruct and integrity-check the compressed B Titr source for the Otto firmware."""
from __future__ import annotations

import base64
import gzip
import hashlib
import sys
from pathlib import Path

EXPECTED_GZIP_SHA256 = "f20658f9fba901de64da9d1bdd9590695f0dc7d3c7413a31f45ebcf292fd3e31"
EXPECTED_SOURCE_SHA256 = "8eef80555225c0201f59e1044cc40eea8dabb43c49bd849089e6f6443fdcd46b"


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: decompress_otto_font.py <font-parts-dir> <output.c>")

    source_dir = Path(sys.argv[1])
    output = Path(sys.argv[2])
    encoded = "".join(
        (source_dir / f"font_b_titr_bold_16_4.part{index}.b64")
        .read_text(encoding="ascii").strip()
        for index in range(1, 5)
    )
    compressed = base64.b64decode(encoded, validate=True)
    if hashlib.sha256(compressed).hexdigest() != EXPECTED_GZIP_SHA256:
        raise ValueError("B Titr font payload checksum mismatch")

    font_source = gzip.decompress(compressed)
    if hashlib.sha256(font_source).hexdigest() != EXPECTED_SOURCE_SHA256:
        raise ValueError("B Titr generated source checksum mismatch")
    if b"font_b_titr_bold_16_4" not in font_source or b"glyph_bitmap" not in font_source:
        raise ValueError("B Titr generated source has an invalid LVGL font descriptor")

    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_suffix(output.suffix + ".tmp")
    temporary.write_bytes(font_source)
    temporary.replace(output)
    print(f"Generated B Titr font source: {output} ({len(font_source)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
