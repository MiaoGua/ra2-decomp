# SPDX-License-Identifier: MIT
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

import compare_image
import hybrid
import link_diag
import paths
import rsrc_pack
from verify_vtable import VerifyError


class FamilyTests(unittest.TestCase):
    def test_icon_images_follow_group_order(self):
        prefix = struct.pack("<BBBBHH", 16, 16, 4, 0, 1, 2)
        group = struct.pack("<HHH", 0, 1, 2) + b"".join(prefix + struct.pack("<IH", n, i)
                                                        for n, i in [(1, 8), (3, 4)])
        ico = rsrc_pack.family_file(group, {4: b"abc", 8: b"z"})
        self.assertEqual(struct.unpack_from("<II", ico, 14), (1, 38))
        self.assertEqual(struct.unpack_from("<II", ico, 30), (3, 39))
        self.assertEqual(ico[38:], b"zabc")

    def test_cursor_mask_height_and_hotspot(self):
        group = struct.pack("<HHH4HIH", 0, 2, 1, 32, 48, 1, 1, 7, 9)
        image = struct.pack("<HH", 1, 12) + b"abc"
        cur = rsrc_pack.family_file(group, {9: image}, cursor=True)
        self.assertEqual(struct.unpack_from("<BBBBHHII", cur, 6), (32, 24, 0, 0, 1, 12, 3, 22))
        self.assertEqual(cur[22:], b"abc")

    def test_inconsistent_group_size_rejected(self):
        group = struct.pack("<HHH4HIH", 0, 2, 1, 32, 48, 1, 1, 4, 9)
        with self.assertRaises(VerifyError):
            rsrc_pack.family_file(group, {9: b"x" * 5}, cursor=True)


class TemplateTests(unittest.TestCase):
    @staticmethod
    def section(typ):
        directory = bytearray()
        for ident, target in [(typ, 24), (7, 48), (1033, 72)]:
            directory += struct.pack("<IIHHHHII", 0, 0, 0, 0, 0, 1,
                                     ident, target | (0x80000000 if target != 72 else 0))
        return bytes(directory) + struct.pack("<4I", 0x1000 + 88, 3, 0, 0) + b"abc"

    @staticmethod
    def record(typ, ident, lang, data):
        return (struct.pack("<II4HIHHII", len(data), 32, 65535, typ, 65535, ident, 0, 0, lang, 0, 0) +
                data + bytes(-len(data) % 4))

    def test_art_has_no_project_intervals(self):
        leaves, project = rsrc_pack.resource_tree(self.section(3), 0x1000)
        self.assertEqual(leaves, {(3, 7, 1033): (88, 3)})
        self.assertEqual(project, [])

    def test_project_excludes_mixed_root_header(self):
        data = self.section(5)
        leaves, project = rsrc_pack.resource_tree(data, 0x1000)
        self.assertEqual([(off, size) for off, size, _ in project],
                         [(16, 8), (24, 24), (48, 24), (72, 16), (88, 3)])
        null = self.record(0, 0, 0, b"")
        record = self.record(5, 7, 1033, b"abc")
        rsrc_pack.verify_records(null + record, data, leaves)
        for invalid in (null, null + record + record, null + self.record(5, 7, 1033, b"abd"),
                        null + self.record(5, 7, 1040, b"abc")):
            with self.subTest(invalid=invalid), self.assertRaises(VerifyError):
                rsrc_pack.verify_records(invalid, data, leaves)

    def test_rejects_output_outside_ignored_build(self):
        with self.assertRaises(ValueError):
            rsrc_pack.build(None, paths.ROOT / "src")


@unittest.skipUnless(shutil.which("wine") and paths.RETAIL.is_file() and
                     all((paths.BIN / exe).is_file() for exe in ("RC.EXE", "CVTRES.EXE", "LINK.EXE")),
                     "requires Wine, the Win32 tools and the player's prepared 1.001 image")
class RetailResourceTests(unittest.TestCase):
    def test_linked_templates_and_art_at_retail_rva(self):
        retail = hybrid.Retail(paths.RETAIL)
        va, size, _, _ = retail.by_name[".rsrc"]
        with tempfile.TemporaryDirectory(dir=paths.WORK) as tmp:
            out = Path(tmp)
            obj, project = rsrc_pack.build(retail, out)
            pad = out / "pad.obj"
            pad.write_bytes(hybrid.write_object([(".bss", hybrid.BSS_FLAGS, None, va - hybrid.IMAGE_BASE - 4096)]))
            image = out / "resources.dll"
            wp = link_diag.wine_path
            subprocess.run(["wine", str(paths.BIN / "LINK.EXE"), "/NOLOGO", "/DLL", "/NOENTRY", "/MACHINE:IX86",
                            "/BASE:0x400000", "/FIXED", "/INCREMENTAL:NO", "/OUT:" + wp(image), wp(pad), wp(obj)],
                           cwd=out, env=link_diag.toolenv()[1], check=True)
            linked_bytes = image.read_bytes()
            pe, = struct.unpack_from("<I", linked_bytes, 0x3C)
            count, = struct.unpack_from("<H", linked_bytes, pe + 6)
            opt_size, = struct.unpack_from("<H", linked_bytes, pe + 20)
            headers = [pe + 24 + opt_size + 40 * i for i in range(count)]
            resource_flags = [struct.unpack_from("<I", linked_bytes, h + 36)[0]
                              for h in headers if linked_bytes[h:h + 8] == b".rsrc\0\0\0"]
            self.assertEqual(resource_flags, [0x40000040])
            linked = [s for s in compare_image.image_sections(linked_bytes) if s[0] == ".rsrc"]
            self.assertEqual(linked, [(".rsrc", va, size, retail.fill(va, size))])
            self.assertEqual(sum(n for _, n, _ in project), 91632)
            for (off, n, _), (next_off, _, _) in zip(project, project[1:]):
                self.assertLessEqual(off + n, next_off)


if __name__ == "__main__":
    unittest.main()
