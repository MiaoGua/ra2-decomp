#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check crt_ident's archive parsing, relocation masking and placement on synthetic data."""

import struct
import unittest

import crt_ident


def obj_with_text(code, reloc_offsets=(), target=None, reloc_type=0x14):
    """Minimal COFF object with one .text section and one external symbol."""
    hdr_size, sec_hdr = 20, 40
    rawptr = hdr_size + sec_hdr
    relptr = rawptr + len(code)
    relocs = b"".join(struct.pack("<IIH", o, int(target is not None), reloc_type) for o in reloc_offsets)
    symptr = relptr + len(relocs)
    sec = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(code), rawptr, relptr, 0, len(reloc_offsets), 0,
                      0x60500020)
    sym = struct.pack("<8sIhHBB", b"_f", 0, 1, 0x20, 2, 0)
    if target is not None:
        sym += struct.pack("<8sIhHBB", target.encode(), 0, 0, 0, 2, 0)
    return struct.pack("<HHIIIHH", 0x14C, 1, 0, symptr, len(sym) // 18, 0, 0) + sec + code + relocs + sym + struct.pack("<I", 4)


def archive(members):
    out = b"!<arch>\n" + b"/".ljust(16) + b"0".ljust(12 + 6 + 6 + 8) + b"4".ljust(10) + b"`\n" + b"\0\0\0\0"
    for name, body in members:
        out += (name + "/").ljust(16).encode() + b"0".ljust(12 + 6 + 6 + 8) + str(len(body)).ljust(10).encode() + b"`\n" + body
        if len(body) & 1:
            out += b"\n"
    return out


class CrtIdentTests(unittest.TestCase):
    def test_archive_and_masking(self):
        code = b"\x55\x8b\xec\xe8\0\0\0\0\x5d\xc3"
        import tempfile, pathlib
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / "x.lib"
            p.write_bytes(archive([("a.obj", obj_with_text(code, [4]))]))
            (name, obj), = crt_ident.archive_members(p)
        self.assertEqual(name, "a.obj")
        (sec,) = crt_ident.code_sections(obj)
        self.assertEqual(sec["mask"], bytes([0, 0, 0, 0, 1, 1, 1, 1, 0, 0]))
        self.assertEqual(sec["symbols"], [("_f", 0, True)])
        sec["runs"] = crt_ident.runs(sec)
        tail = b"\xcc" * 3 + b"\x55\x8b\xec\xe8\x12\x34\x56\x78\x5d\xc3" + b"\xcc" * 3
        self.assertEqual(crt_ident.candidates(sec, tail), [3])

    def test_census_rejects_a_name_at_multiple_addresses(self):
        def row(pos):
            return {"name": "_callee", "address": hex(pos), "size": "3"}
        self.assertEqual(crt_ident.named_extents([row(32), row(32)], 16), {"_callee": (16, 3)})
        self.assertIsNone(crt_ident.named_extents([row(32), row(64), row(32)], 16)["_callee"])

    def test_named_rel32_places_complete_body_before_a_one_byte_suffix(self):
        # Object addend +2: the linked operand refers to callee+2.
        (caller,) = crt_ident.code_sections(obj_with_text(b"\xe8\x02\0\0\0", [1], "_callee"))
        self.assertEqual(caller["calls"], [(1, "_callee")])
        caller.update(id=0, member_key=0, cands=[0])
        callee = {"id": 1, "member_key": 1, "cands": [10, 20], "size": 3, "align": 1,
                  "symbols": [("_callee", 0, True)], "calls": []}
        suffix = {"id": 2, "member_key": 2, "cands": [12], "size": 1, "align": 1,
                  "symbols": [("_other", 0, True)], "calls": []}
        secs = [caller, callee, suffix]
        fn = {"_f": (0, 5), "_callee": (10, 3)}
        tail = b"\xe8\x07\0\0\0" + bytes(5) + b"\x33\xc0\xc3"
        anchors = crt_ident.referenced_sections(secs, tail, fn, {0: 0})
        self.assertEqual(anchors, {1: 10})
        for hypothetical in ({}, {0: 1}):
            self.assertFalse(crt_ident.referenced_sections(secs, tail, fn, hypothetical))
        placed, _, _ = crt_ident.identify(secs, tail, {**anchors, 0: 0, 2: 12})
        self.assertEqual(placed, {1: 10, 0: 0})
        for extent in ((20, 3), (10, 1), (11, 3)):
            with self.subTest(extent=extent):
                self.assertFalse(crt_ident.referenced_sections(secs, tail, {**fn, "_callee": extent}, {0: 0}))
        self.assertFalse(crt_ident.referenced_sections(secs + [dict(callee, id=3)], tail, fn, {0: 0}))
        second = dict(caller, id=3, cands=[15], symbols=[("_second", 0, True)])
        conflict = tail.ljust(15, b"\0") + b"\xe8\x02\0\0\0"
        self.assertFalse(crt_ident.referenced_sections(secs + [second], conflict, {**fn, "_second": (15, 5)}, {0: 0, 3: 15}))

    def test_named_getter_requires_complete_relocated_body_and_unique_definition(self):
        obj = obj_with_text(b"\xa1\x04\x00\x00\x00\xc3", [1], "_var", reloc_type=6)
        sec, = crt_ident.code_sections(obj)
        sec.update(id=3, cands=[0, 6])
        funcs = {"_f": (6, 6)}
        tail = b"\xa1" + struct.pack("<I", 0x801000) + b"\xc3"
        tail += b"\xa1" + struct.pack("<I", 0x802004) + b"\xc3"
        bindings = {"_var": 0x802000}
        self.assertEqual(crt_ident.referenced_sections([sec], tail, funcs, {}, bindings=bindings), {3: 6})
        for candidates, locs in [([sec], {}), ([sec], {"_var": 0x801000}), ([sec, dict(sec, id=4)], bindings)]:
            self.assertFalse(crt_ident.referenced_sections(candidates, tail, funcs, {}, bindings=locs))

    def test_project_wrapper_requires_independent_incoming_and_outgoing_targets(self):
        base = 0x400000
        # Wrapper has a +2 addend. The two copies branch to different functions.
        (wrapper,) = crt_ident.code_sections(obj_with_text(b"\xe8\x02\0\0\0\xc3", [1], "_free"))
        wrapper.update(id=0, member_key=0, library="first.lib", cands=[0, 16])
        rival = dict(wrapper, id=1, member_key=1, symbols=[("_rival", 0, True)], calls=[(1, "_other")])
        later = dict(wrapper, id=2, library="later.lib")
        secs = [wrapper, rival, later]
        tail = b"\xe8" + struct.pack("<i", 32 + 2 - 5) + b"\xc3" + bytes(10)
        tail += b"\xe8" + struct.pack("<i", 48 + 2 - 21) + b"\xc3"
        hints = {"_f": base, "_free": base + 32, "_other": base + 48}
        claims = crt_ident.project_wrapper_claims(secs, tail, base, hints)
        self.assertEqual(claims, {(0, 0, 6)})
        anchors = crt_ident.referenced_sections(secs, tail, {}, {1: 0}, claims)
        placed, _, _ = crt_ident.identify(secs, tail, {**anchors, 1: 0})
        self.assertEqual(placed, {0: 0})
        for change in [{"_f": base + 16}, {"_free": base + 48}, {"_free": base}]:
            self.assertFalse(crt_ident.project_wrapper_claims(secs, tail, base, {**hints, **change}))
        self.assertFalse(crt_ident.project_wrapper_claims(secs, tail, base, {"_f": base}))
        self.assertFalse(crt_ident.project_wrapper_claims([wrapper, dict(wrapper, id=3)], tail, base, hints))
        alias = dict(wrapper, symbols=wrapper["symbols"] + [("_alias", 0, True)])
        self.assertFalse(crt_ident.project_wrapper_claims([alias], tail, base, {**hints, "_alias": base + 16}))
        # Independent claims for overlapping sections do not override each other.
        same_call = dict(rival, calls=wrapper["calls"])
        claims = crt_ident.project_wrapper_claims([wrapper, same_call], tail, base, {**hints, "_rival": base})
        self.assertFalse(crt_ident.referenced_sections([wrapper, same_call], tail, {}, {}, claims))

    def test_conflicting_alias_positions_and_overlapping_bodies_have_no_anchor(self):
        caller = {"id": 0, "size": 10, "symbols": [("_caller", 0, True)], "cands": [0],
                  "calls": [(1, "_first"), (6, "_second")], "data": bytes(10)}
        first = {"id": 1, "size": 3, "symbols": [("_first", 0, True)], "cands": [20], "calls": []}
        for second_va, alias, expected in [(20, True, {1: 20}), (24, True, {}),
                                           (22, False, {}), (23, False, {1: 20, 2: 23})]:
            with self.subTest(addr=second_va, alias=alias):
                tail = b"\xe8" + struct.pack("<i", 20 - 5) + b"\xe8" + struct.pack("<i", second_va - 10)
                fn = {"_caller": (0, 10), "_first": (20, 3), "_second": (second_va, 3)}
                if alias:
                    callees = [dict(first, symbols=first["symbols"] + [("_second", 0, True)],
                                    cands=[20, second_va])]
                else:
                    callees = [first, dict(first, id=2, symbols=[("_second", 0, True)], cands=[second_va])]
                self.assertEqual(crt_ident.referenced_sections([caller, *callees], tail, fn, {0: 0}), expected)

    def test_identify_uses_member_contiguity(self):
        def sec(i, member, size, cands):
            return {"id": i, "member_key": member, "cands": cands, "size": size, "align": 1, "order": (0, member, i)}
        # section 1 is unique; section 2 (same member) matches at 20 and 50, only 20 touches section 1
        secs = [sec(0, 0, 10, [10]), sec(1, 0, 10, [20, 50])]
        placed, alive, inferred = crt_ident.identify(secs, bytes(100))
        self.assertEqual(placed, {0: 10, 1: 20})
        self.assertFalse(alive)

    def test_identical_siblings_are_order_inferred(self):
        def sec(i, size, cands):
            return {"id": i, "member_key": 0, "cands": cands, "size": size, "align": 1, "order": (0, 0, i)}
        placed, alive, inferred = crt_ident.identify([sec(0, 8, [0, 100]), sec(1, 8, [0, 100]), sec(2, 4, [150])], bytes(200))
        self.assertEqual(placed, {0: 0, 1: 100, 2: 150})
        self.assertEqual(inferred, {0, 1})
        # without a placed sibling nothing is invented
        placed, alive, inferred = crt_ident.identify([sec(0, 8, [0, 100]), sec(1, 8, [0, 100])], bytes(200))
        self.assertFalse(placed)


if __name__ == "__main__":
    unittest.main()
