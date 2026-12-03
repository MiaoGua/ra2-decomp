#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""stubgen: layout arithmetic, /ORDER spelling and a full plan over a synthetic object set."""

import json
from pathlib import Path
import tempfile
import unittest

import coffgen
import stubgen


class HelperTests(unittest.TestCase):
    def test_name_address(self):
        self.assertEqual(stubgen.name_address("?FUN_0041EC90@AITriggerTypeClass@@QAE_NXZ"), 0x41EC90)
        self.assertEqual(stubgen.name_address("_FUN_00729E50@4"), 0x729E50)
        self.assertEqual(stubgen.name_address("?VT_007E16B0@@3PADA"), 0x7E16B0)
        self.assertEqual(stubgen.name_address("?DAT_00B1CF70@@3HA"), 0xB1CF70)
        self.assertIsNone(stubgen.name_address("?Reset@Obj_007B4620@@QAEXXZ"))   # receiver, not method
        self.assertIsNone(stubgen.name_address("??0?$HashTable_006249A0@H@@QAE@XZ"))
        self.assertIsNone(stubgen.name_address("_FUN_00000010"))                # outside the image

    def test_order_name(self):
        self.assertEqual(stubgen.order_name("_FUN_00729E50@4"), "FUN_00729E50@4")
        self.assertEqual(stubgen.order_name("?stub_00401000@@YAXXZ"), "?stub_00401000@@YAXXZ")
        self.assertEqual(stubgen.order_name("@lzo1x_1_compress@20"), "@lzo1x_1_compress@20")

    def test_stub_layout_uses_the_whole_slot(self):
        entries = [["0x401000", "0xD", "0x3", "nop", "engine", []],
                   ["0x401010", "0x5", "0x1", "mixed", "engine", []],
                   ["0x401016", "0x4", "0x0", "none", "engine", []]]
        self.assertEqual(stubgen.stub_layout(entries), [(0x401000, 0x10, 16), (0x401010, 0x6, 16),
                                                       (0x401016, 0x4, 2)])

    def test_native_text_padding_requires_the_incoming_alignment(self):
        self.assertEqual(stubgen.native_text_padding(0x40100a, b"\xcc" * 6, 16), 6)
        self.assertEqual(stubgen.native_text_padding(0x40100a, b"\xcc" * 6, 4), 0)
        self.assertEqual(stubgen.native_text_padding(0x40100a, b"\x90" * 6, 16), 0)
        self.assertEqual(stubgen.native_text_padding(0x401007, b"\x33\xc0\xc3" + b"\xcc" * 6, 16), 6)

    def test_inferred_boundary_needs_complete_distinct_archive_run_and_identified_neighbors(self):
        a = dict(addr="0x401000", len=0x11, library="A")
        b = dict(addr="0x401020", len=7, library="B")
        c = dict(addr="0x401027", len=3, library="B")
        placed = {0x401000, 0x401020, 0x401027}
        self.assertEqual(stubgen.archive_run_boundaries([a, b, c], placed), {(0x401011, 15): "B"})
        for secs, present in (([a, b, dict(c, library="A")], placed), ([dict(a, library="B"), b, c], placed),
                              ([a, dict(b, inferred_by_order=True), c], placed), ([dict(a, inferred_by_order=True), b, c], placed),
                              ([a, b, c], placed - {0x401000}), ([a, b, c], placed - {0x401027}),
                              ([a, dict(b, len=6), c], placed)):
            self.assertFalse(stubgen.archive_run_boundaries(secs, present))

    def test_archive_boundary_preserves_mixed_or_rejected_gaps(self):
        start = 0x401011
        self.assertTrue(stubgen.archive_paragraph(start, b"\xcc" * 15, set()))
        self.assertFalse(stubgen.archive_paragraph(start, b"\x90" + b"\xcc" * 14, set()))
        self.assertFalse(stubgen.archive_paragraph(start, b"\xcc" * 15, {(start, 15)}))
        self.assertFalse(stubgen.archive_paragraph(start, b"\xcc" * 14, set()))

    def test_only_surviving_unambiguous_archive_references_supply_tail_code(self):
        code = {("_a", 0x401007): b"\x33\xc0\xc3", ("_b", 0x401007): b"\xc3"}
        piece = {"origin": "library", "relocs": [(20, "_a@pin00401007", coffgen.REL_DIR32)]}
        self.assertEqual(stubgen.referenced_tail_code([piece], code),
                         {0x401007: ("_a", b"\x33\xc0\xc3")})
        self.assertFalse(stubgen.referenced_tail_code([dict(piece, origin="project")], code))
        other = {"origin": "library", "relocs": [(4, "_b@pin00401007", coffgen.REL_DIR32)]}
        self.assertFalse(stubgen.referenced_tail_code([piece, other], code))

    def test_looks_like_function(self):
        self.assertTrue(stubgen.looks_like_function("?F@@YAXXZ", set()))
        self.assertFalse(stubgen.looks_like_function("?g@@3HA", set()))
        self.assertFalse(stubgen.looks_like_function("??_7X@@6B@", set()))
        self.assertTrue(stubgen.looks_like_function("_f", {"_f"}))
        self.assertTrue(stubgen.looks_like_function("_api@8", set()))


class TextPaddingPlanTests(unittest.TestCase):
    def test_native_alignment_omits_the_comdat_and_rejection_restores_explicit_fill(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            objdir = root / "obj"
            objdir.mkdir()
            writer = coffgen.ObjectWriter()
            writer.add_code_comdat(["_a"], 10, 16)
            writer.add_code_comdat(["_b"], 16, 16)
            (objdir / "x.obj").write_bytes(writer.build())
            (objdir / "objects.json").write_text(json.dumps({"objects": [{"source": "x.cpp", "object": "x.obj"}]}))
            manifest = [{"tu": "x.cpp", "addr": f"0x{va:X}", "sym": name, "len": hex(size), "status": "matched"}
                        for va, name, size in [(0x401000, "_a", 10), (0x401010, "_b", 16)]]
            extents = [["0x401000", "0xA", "0x6", "int3", "engine", []],
                       ["0x401010", "0x10", "0", "none", "engine", []]]

            class Retail:
                def fill(self, va, length):
                    return bytes([0xcc]) * length

            for rejected in ((), ((0x40100a, 6),)):
                out = root / "stubs"
                plan = stubgen.plan(objdir, set(), out, manifest=manifest, extents=extents, symbol_bindings={},
                                    retail=Retail(), data_reject=rejected)
                symbols = {s[1] for s in coffgen.read_symbols((out / "stubs.obj").read_bytes()) if s[3] > 0}
                self.assertEqual("?gap_00401000@@YAXXZ" in symbols, bool(rejected))
                self.assertEqual([0x40100a, 6, "project", "LINK alignment before _b"] in plan["text_pieces"],
                                 not rejected)


class PlanTests(unittest.TestCase):
    EXTENTS = [["0x401000", "0xD", "0x3", "nop", "engine", []],
               ["0x401010", "0x20", "0x0", "none", "engine", []],
               ["0x401030", "0x5", "0xB", "mixed", "engine", []],
               ["0x401040", "0x3", "0xD", "nop", "engine", []],
               ["0x7C8A8E", "0x10", "0x0", "none", "crt", []]]
    MANIFEST = [{"tu": "match/a.cpp", "addr": "0x401000", "sym": "?M@@YAXXZ", "len": "0x10", "status": "matched"},
                {"tu": "match/a.cpp", "addr": "0x401030", "sym": "?P@@YAXXZ", "len": "0x5", "status": "partial"},
                {"tu": "match/a.cpp", "addr": "0x401040", "sym": "?S@@YAXXZ", "len": "0x3", "status": "matched"}]
    BINDINGS = {"?Callee@@YAXXZ": "0x00401010", "match/a.cpp::?Alias@@YAXXZ": "0x00401000"}

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = Path(self.tmp.name)
        objdir = root / "obj"
        (objdir / "match").mkdir(parents=True)
        w = coffgen.ObjectWriter()
        w.add_code_comdat(["?M@@YAXXZ"], 0x10)
        w.add_code_comdat(["?P@@YAXXZ"], 0x10)
        w.add_code_comdat(["?S@@YAXXZ"], 0x10)
        w.set_anchor(["?Callee@@YAXXZ", "_FUN_007C8A8E", "?DAT_00812000@@3HA", "?Unknown@@YAXXZ",
                      "?Alias@@YAXXZ", "?P@@YAXXZ", "_lib_func"])
        data = bytearray(w.build())
        # make ?S static, as VC6 emits file-local functions
        idx = next(i for i, name, *_ in coffgen.read_symbols(bytes(data)) if name == "?S@@YAXXZ")
        symptr = int.from_bytes(data[8:12], "little")
        data[symptr + 18 * idx + 16] = coffgen.CLASS_STATIC
        (objdir / "match/a.obj").write_bytes(bytes(data))
        (objdir / "objects.json").write_text(json.dumps(
            {"success": True, "objects": [{"object": "match/a.obj", "source": "match/a.cpp"}]}))
        self.out = root / "out"
        self.result = stubgen.plan(objdir, {"_lib_func"}, self.out, manifest=self.MANIFEST,
                                   extents=self.EXTENTS, symbol_bindings=self.BINDINGS)

    def tearDown(self):
        self.tmp.cleanup()

    def stub_symbols(self):
        return {name: (section, value, scl) for _, name, value, section, scl, _ in
                coffgen.read_symbols((self.out / "stubs.obj").read_bytes())}

    def test_order_and_placement(self):
        order = (self.out / "order.txt").read_text().split()
        self.assertEqual(order, ["?M@@YAXXZ", "?stub_00401010@@YAXXZ", "?stub_00401030@@YAXXZ",
                                 "?static_00401040@@YAXXZ"])
        kinds = [(p["addr"], p["kind"]) for p in self.result["placed"]]
        self.assertEqual(kinds, [("0x401000", "matched"), ("0x401010", "stub"), ("0x401030", "stub"),
                                 ("0x401040", "matched")])
        self.assertEqual(self.result["static_functions_promoted"], 1)

    def test_stub_names_and_partial_displacement(self):
        syms = self.stub_symbols()
        self.assertGreater(syms["?Callee@@YAXXZ"][0], 0)          # defined by the 0x401010 stub
        self.assertGreater(syms["?P@@YAXXZ"][0], 0)               # partial row: the stub owns its name
        self.assertEqual(syms["?Alias@@YAXXZ"][2], 105)           # second name of a matched function
        # COMMON sized to the next known data address (here: the end of .data)
        self.assertEqual(syms["?DAT_00812000@@3HA"], (0, 0x367BE4, 2))
        self.assertGreater(syms["?Unknown@@YAXXZ"][0], 0)        # unbound function: tail stub
        copy = self.out / "objects/match/a.obj"
        names = {name: section for _, name, _, section, scl, _ in coffgen.read_symbols(copy.read_bytes())
                 if scl == 2}
        self.assertEqual(names["?P@@YAXXZ"], 0)                   # reference kept, definition renamed
        self.assertTrue(any(n.startswith("__displaced_00401030") for n in names))
        self.assertIn("?static_00401040@@YAXXZ", names)
        self.assertEqual(self.result["extra_stubs"]["code_unbound"], 1)
        self.assertNotIn("_lib_func", syms)                       # a library provides it

    def test_stub_sizes_cover_the_retail_slot(self):
        data = (self.out / "stubs.obj").read_bytes()
        sizes = {}
        for _, name, value, section, scl, _ in coffgen.read_symbols(data):
            if name.startswith("?stub_") and scl == 2:
                sizes[name] = int.from_bytes(data[20 + 40 * (section - 1) + 16:20 + 40 * (section - 1) + 20],
                                             "little")
        self.assertEqual(sizes, {"?stub_00401010@@YAXXZ": 0x20, "?stub_00401030@@YAXXZ": 0x10})


class DuplicateDefinerTests(unittest.TestCase):
    """A name two TUs define (a scalar deleting destructor, COMDAT ANY): M1 sizes the slot from the matched
    row's own body, not from whichever definer the link order puts first."""
    EXTENTS = [["0x401000", "0x10", "0x0", "none", "engine", []],
               ["0x401010", "0x30", "0x0", "none", "engine", []]]
    MANIFEST = [{"tu": "match/x.cpp", "addr": "0x401000", "sym": "?X@@YAXXZ", "len": "0x10", "status": "matched"},
                {"tu": "match/y.cpp", "addr": "0x401010", "sym": "?G@@YAXXZ", "len": "0x30", "status": "matched"}]

    def plan(self, x_size, y_size):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            objdir = root / "obj"
            (objdir / "match").mkdir(parents=True)
            for name, syms in (("x", [(["?X@@YAXXZ"], 0x10), (["?G@@YAXXZ"], x_size)]),
                               ("y", [(["?G@@YAXXZ"], y_size)])):
                w = coffgen.ObjectWriter()
                for names, size in syms:
                    w.add_code_comdat(names, size)
                w.set_anchor([])
                (objdir / f"match/{name}.obj").write_bytes(w.build())
            (objdir / "objects.json").write_text(json.dumps({"success": True, "objects": [
                {"object": "match/x.obj", "source": "match/x.cpp"},
                {"object": "match/y.obj", "source": "match/y.cpp"}]}))
            result = stubgen.plan(objdir, set(), root / "out", manifest=self.MANIFEST, extents=self.EXTENTS,
                                  symbol_bindings={})
            return result, (root / "out/order.txt").read_text().split()

    def test_differing_earlier_definer_does_not_win_the_slot(self):
        result, order = self.plan(0x10, 0x30)
        self.assertEqual(order, ["?X@@YAXXZ", "?dup_00401010@@YAXXZ"])
        row = next(p for p in result["placed"] if p["addr"] == "0x401010")
        self.assertEqual(row["object_size"], "0x30")
        self.assertEqual(result["matched_symbol_at_several_addresses"], [{"addr": "0x401010", "symbol": "?G@@YAXXZ"}])

    def test_identical_definers_keep_the_real_name(self):
        result, order = self.plan(0x30, 0x30)
        self.assertEqual(order, ["?X@@YAXXZ", "?G@@YAXXZ"])


class AsmObjectPlanTests(unittest.TestCase):
    """A hand-written assembly object is one COMDAT holding two byte-packed routines."""
    EXTENTS = [["0x401000", "0x10", "0x0", "none", "engine", []],
               ["0x401010", "0x10", "0x0", "none", "engine", []],
               ["0x401020", "0x10", "0x0", "none", "engine", []],
               ["0x7C8A8E", "0x10", "0x0", "none", "crt", []]]
    MANIFEST = [{"tu": "match/asm/o.asm", "addr": "0x401000", "sym": "_Head", "len": "0x10", "status": "matched"},
                {"tu": "match/asm/o.asm", "addr": "0x401010", "sym": "_Tail", "len": "0x10", "status": "matched"}]

    def test_asm_tail_keeps_only_compiled_nops_inside_its_matching_slot(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            objdir = root / "obj"
            objdir.mkdir()
            (objdir / "objects.json").write_text(json.dumps({"objects": [{"source": "x.asm", "object": "x.obj"}]}))
            manifest = [dict(tu="x.asm", addr="0x401000", sym="_a", len="0xD", status="matched")]
            for compiled, original, gap, keep in ((b"\x90" * 3, b"\x90" * 3, 3, True),
                                                  (b"\x90" * 3, b"\xcc" * 3, 3, False),
                                                  (b"\x90" * 3, b"\x90" * 3, 2, False),
                                                  (b"\x90\xc3\x90", b"\x90\xc3\x90", 3, False)):
                code = b"\xc3" * 13
                writer = coffgen.ObjectWriter()
                writer.add_code_comdat(["_a"], 16, fill=code + compiled)
                (objdir / "x.obj").write_bytes(writer.build())
                class Retail:
                    def fill(self, va, size):
                        return (code + original)[va - 0x401000:va - 0x401000 + size]

                result = stubgen.plan(objdir, set(), root / "out", manifest=manifest,
                                      extents=[["0x401000", "0xD", hex(gap), "nop", "engine", []]],
                                      symbol_bindings={}, retail=Retail())
                self.assertEqual(result["text_pieces"], [[0x401000, 16 if keep else 13, "project", "_a"]])
                self.assertEqual(bool(result["hybrid_padding_trimmed"]), not keep)

    def test_renamed_asm_provider_uses_its_own_section_when_trimming(self):
        from test_hybrid import FakeRetail
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            cpp = coffgen.ObjectWriter()
            cpp.add_code_comdat(["_first"], 16, fill=0xc3)
            cpp.add_code_comdat(["_method"], 16, fill=0xcc)
            asm = coffgen.ObjectWriter()
            asm.add_code_comdat(["_method"], 16, fill=b"\xc3" * 13 + b"\x90" * 3)
            (root / "a.obj").write_bytes(cpp.build())
            (root / "b.obj").write_bytes(asm.build())
            (root / "objects.json").write_text(json.dumps({"objects": [{"source": "a.cpp", "object": "a.obj"},
                                                                      {"source": "b.asm", "object": "b.obj"}]}))
            extents = [["0x401000", "0x10", "0", "none", "engine", []], ["0x401010", "0xd", "3", "mixed", "engine", []]]
            manifest = [dict(tu="a.cpp", addr="0x401000", len="0x10", sym="_first", status="matched"),
                        dict(tu="b.asm", addr="0x401010", len="0xd", sym="_method", status="matched")]
            retail = FakeRetail()
            retail.patch(0x401000, b"\xc3" * 29 + b"\x91" * 3)
            result = stubgen.plan(root, set(), root / "out", manifest=manifest, extents=extents,
                                  symbol_bindings={}, retail=retail)
            self.assertIn([0x401010, 13, "project", "?dup_00401010@@YAXXZ"], result["text_pieces"])
            self.assertEqual(result["hybrid_padding_trimmed"], ["0x401010"])

    def test_interior_routine_shares_the_head_placement(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "obj/match/asm").mkdir(parents=True)
            w = coffgen.ObjectWriter()
            w.add_code_comdat(["_Head", "_Tail"], 0x20, 1)
            data = bytearray(w.build())
            symptr = int.from_bytes(data[8:12], "little")
            idx = next(i for i, name, *_ in coffgen.read_symbols(bytes(data)) if name == "_Tail")
            data[symptr + 18 * idx + 8:symptr + 18 * idx + 12] = (0x10).to_bytes(4, "little")   # interior label
            (root / "obj/match/asm/o.obj").write_bytes(bytes(data))
            (root / "obj/objects.json").write_text(json.dumps(
                {"success": True, "objects": [{"object": "match/asm/o.obj", "source": "match/asm/o.asm"}]}))
            result = stubgen.plan(root / "obj", set(), root / "out", manifest=self.MANIFEST,
                                  extents=self.EXTENTS, symbol_bindings={})
            order = (root / "out/order.txt").read_text().split()
            self.assertEqual(order[:2], ["Head", "?stub_00401020@@YAXXZ"])
            kinds = [(p["addr"], p["kind"]) for p in result["placed"]][:2]
            self.assertEqual(kinds, [("0x401000", "matched"), ("0x401020", "stub")])



if __name__ == "__main__":
    unittest.main()
