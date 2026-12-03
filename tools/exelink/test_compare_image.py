#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""compare_image: bytes by origin."""

import io
import sys
from contextlib import redirect_stdout
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare_image  # noqa: E402


class OriginCounts(unittest.TestCase):
    def test_pieces_count_by_origin_and_the_rest_is_retail(self):
        sections = [(".text", 0x1000, 0x100, bytes(0x100)), (".data", 0x2000, 0x80, bytes(0x40))]
        pieces = [[".text", 0x1000, 0x20, "project", "a"], [".text", 0x1040, 0x10, "library", "b"],
                  [".data", 0x2030, 0x20, "project", "c"]]
        c = compare_image.origin_counts(sections, pieces)
        self.assertEqual(c[".text"], {"vsize": 0x100, "file": 0x100, "project": 0x20, "library": 0x10, "retail": 0xD0})
        # an uninitialised tail counts in the virtual size
        self.assertEqual(c[".data"]["project"], 0x20)
        self.assertEqual(c[".data"]["retail"], 0x60)

    def test_compiled_art_is_visible_in_section_and_total_counts(self):
        sections = [(".rsrc", 0x1000, 16, bytes(16))]
        pieces = [[".rsrc", 0x1000, 6, "art", "icon"], [".rsrc", 0x1006, 10, "project", "menu"]]
        counts = compare_image.origin_counts(sections, pieces)
        self.assertEqual(counts[".rsrc"], {"vsize": 16, "file": 16, "project": 10, "library": 0,
                                           "art": 6, "retail": 0})
        stream = io.StringIO()
        with redirect_stdout(stream):
            compare_image.print_origins(counts)
        for line in stream.getvalue().splitlines()[1:]:
            self.assertRegex(line, r"art\s+6\s+\(37.50%\).*retail fill\s+0\s+\( 0.00%\)")

    def test_explicit_retail_and_unlisted_bytes_both_count_as_fill(self):
        sections = [(".rsrc", 0x1000, 16, bytes(16))]
        pieces = [[".rsrc", 0x1000, 6, "retail", "icon"], [".rsrc", 0x1008, 8, "project", "menu"]]
        c = compare_image.origin_counts(sections, pieces)[".rsrc"]
        self.assertEqual((c["project"], c["retail"]), (8, 8))

    def test_a_piece_outside_the_section_is_clipped(self):
        c = compare_image.origin_counts([(".text", 0x1000, 0x10, bytes(0x10))], [[".text", 0x1008, 0x100, "project", "a"]])
        self.assertEqual(c[".text"]["project"], 8)


if __name__ == "__main__":
    unittest.main()
