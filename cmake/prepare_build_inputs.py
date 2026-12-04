#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 ra2-decomp contributors
"""Generate standalone build inputs for modern MSVC/CMake builds:
1. Staged header overlay in include/ (include/ over reference/tibsun/code)
2. Win32 icon/cursor art in resources/ (extracted from orig/gamemd.exe when present,
   or synthesized minimal valid .ico/.cur placeholders when absent)
3. Optional de-duplicated archived MASM sources in asm/ (--with-asm)
4. Optional binkw32.lib COFF import library (--with-bink-lib)
"""

from __future__ import annotations

import argparse
import csv
import re
import struct
import sys
from pathlib import Path


FAMILIES = {
    (14, 93): "sun.ico",
    (14, 160): "checked.ico",
    (14, 161): "unchecked.ico",
    (14, 162): "greyed.ico",
    (12, 104): "pointer.cur",
}
LANG_EN_US = 0x0409

# Routines in archived TibSun .asm files that Red Alert 2 replaces in src/ra2asm/*.asm.
RETIRED_ASM_PROCS = {
    "src/detproc.asm": ["Detect_MMX_Availability"],
    "src/isoasm.asm": ["Iso_Blit_Asm1"],
    "src/winasm.asm": [
        "Draw_Voxel_Regular_Normals_ASM",
        "Draw_Voxel_Reverse_Normals_ASM",
        "Draw_Voxel_Regular_Lighting_Normals_ASM",
        "Draw_Voxel_Reverse_Lighting_Normals_ASM",
        "Draw_Voxel_Regular_ASM",
        "Draw_Voxel_Reverse_ASM",
    ],
}


def write_if_changed(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_file() and path.read_bytes() == data:
        return
    path.write_bytes(data)


def generate_bink_lib(repo_root: Path, out_lib: Path) -> None:
    exelink_dir = repo_root / "tools" / "exelink"
    sys.path.insert(0, str(exelink_dir))
    import implib  # type: ignore

    def_path = exelink_dir / "binkw32.def"
    hints: dict[str, int] = {}
    library, exports = implib.parse_def(def_path.read_text(encoding="latin-1"), hints=hints)
    dll = library if "." in library else library + ".dll"
    data = implib.write_library(dll, exports, hints=hints)
    write_if_changed(out_lib, data)


def extract_rsrc_section(exe_bytes: bytes) -> tuple[bytes, int] | None:
    if len(exe_bytes) < 0x40 or exe_bytes[:2] != b"MZ":
        return None
    pe_off = struct.unpack_from("<I", exe_bytes, 0x3C)[0]
    if pe_off + 24 > len(exe_bytes) or exe_bytes[pe_off : pe_off + 4] != b"PE\x00\x00":
        return None
    num_sections = struct.unpack_from("<H", exe_bytes, pe_off + 6)[0]
    opt_size = struct.unpack_from("<H", exe_bytes, pe_off + 20)[0]
    sec_table = pe_off + 24 + opt_size
    for i in range(num_sections):
        off = sec_table + 40 * i
        if off + 40 > len(exe_bytes):
            return None
        name = exe_bytes[off : off + 8].rstrip(b"\x00").decode("latin-1", errors="ignore")
        vsize, rva, raw_size, raw_ptr = struct.unpack_from("<IIII", exe_bytes, off + 8)
        if name == ".rsrc":
            size = min(vsize, raw_size) if vsize else raw_size
            return exe_bytes[raw_ptr : raw_ptr + size], rva
    return None


def parse_rsrc_leaves(section: bytes, rva: int) -> dict[tuple[int, int, int], tuple[int, int]]:
    leaves: dict[tuple[int, int, int], tuple[int, int]] = {}

    def walk(offset: int, key: tuple[int, ...]) -> None:
        *_, named, count = struct.unpack_from("<II4H", section, offset)
        end = offset + 16 + 8 * (named + count)
        for entry in range(offset + 16 + 8 * named, end, 8):
            ident, dest = struct.unpack_from("<II", section, entry)
            child = key + (ident,)
            if len(child) < 3:
                if dest & 0x80000000:
                    walk(dest & 0x7FFFFFFF, child)
            else:
                if not (dest & 0x80000000):
                    addr, size, _, _ = struct.unpack_from("<IIII", section, dest)
                    start = addr - rva
                    if 0 <= start <= start + size <= len(section):
                        leaves[(child[0], child[1], child[2])] = (start, size)

    walk(0, ())
    return leaves


def reconstruct_family(groups: bytes, images: dict[int, bytes], cursor: bool) -> bytes:
    reserved, kind, count = struct.unpack_from("<HHH", groups)
    if reserved or kind != (2 if cursor else 1) or len(groups) != 6 + 14 * count:
        raise ValueError("invalid icon/cursor group")
    head, body = bytearray(groups[:6]), bytearray()
    for pos in range(6, len(groups), 14):
        size, number = struct.unpack_from("<IH", groups, pos + 8)
        image = images[number]
        if cursor:
            width, height = struct.unpack_from("<HH", groups, pos)
            head += struct.pack("<BBBB", width % 256, (height // 2) % 256, 0, 0) + image[:4]
            image = image[4:]
        else:
            head += groups[pos : pos + 8]
        head += struct.pack("<II", len(image), 6 + 16 * count + len(body))
        body += image
    return bytes(head + body)


def make_placeholder_art(cursor: bool) -> bytes:
    # Valid 16x16 1-bpp DIB icon/cursor so RC.EXE succeeds without external assets.
    xor_mask = bytes(64)  # 16 rows * 4 bytes/row
    and_mask = bytes([0xFF, 0xFF, 0x00, 0x00] * 16)
    bih = struct.pack("<IiiHHIIiiII", 40, 16, 32, 1, 1, 0, len(xor_mask) + len(and_mask), 0, 0, 2, 0)
    palette = struct.pack("<II", 0x00000000, 0x00FFFFFF)
    dib = bih + palette + xor_mask + and_mask
    kind = 2 if cursor else 1
    entry = struct.pack("<BBBBHHII", 16, 16, 2, 0, 0 if cursor else 1, 0 if cursor else 1, len(dib), 22)
    return struct.pack("<HHH", 0, kind, 1) + entry + dib


def prepare_resources(repo_root: Path, res_dir: Path) -> None:
    res_dir.mkdir(parents=True, exist_ok=True)
    orig_exe = repo_root / "orig" / "gamemd.exe"
    extracted = False
    if orig_exe.is_file():
        rsrc = extract_rsrc_section(orig_exe.read_bytes())
        if rsrc is not None:
            section, rva = rsrc
            leaves = parse_rsrc_leaves(section, rva)
            try:
                for (typ, ident), filename in FAMILIES.items():
                    start, length = leaves[(typ, ident, LANG_EN_US)]
                    image_type = 1 if typ == 12 else 3
                    images = {
                        i: section[o : o + n]
                        for (t, i, lang), (o, n) in leaves.items()
                        if t == image_type and lang == LANG_EN_US
                    }
                    art = reconstruct_family(section[start : start + length], images, typ == 12)
                    write_if_changed(res_dir / filename, art)
                extracted = True
            except (KeyError, ValueError, struct.error):
                extracted = False

    if not extracted:
        for (typ, _), filename in FAMILIES.items():
            write_if_changed(res_dir / filename, make_placeholder_art(cursor=(typ == 12)))


def strip_procs(asm_text: str, procs: list[str]) -> str:
    out = asm_text
    for proc in procs:
        pat = re.compile(
            r"(^[ \t]*" + re.escape(proc) + r"[ \t]+proc\b.*?^[ \t]*" + re.escape(proc) + r"[ \t]+endp\b[^\n]*\n?)",
            re.I | re.M | re.S,
        )
        out, n = pat.subn(f"; Retired {proc} (provided by src/ra2asm/)\n", out)
        if n != 1:
            raise ValueError(f"Expected exactly 1 PROC block for {proc}, found {n}")
    return out


def prepare_asm(repo_root: Path, asm_dir: Path) -> None:
    asm_dir.mkdir(parents=True, exist_ok=True)
    for rel, procs in RETIRED_ASM_PROCS.items():
        src = repo_root / rel
        stripped = strip_procs(src.read_text(encoding="latin-1"), procs)
        # Prefix with tibsun_ so MSBuild MASM object names never collide with src/ra2asm/*.asm.
        write_if_changed(asm_dir / f"tibsun_{Path(rel).name}", stripped.encode("latin-1"))


def sync_headers(repo_root: Path, stage_dir: Path) -> None:
    """Overlay include/ on top of reference/tibsun/code into stage_dir in one fast Python pass."""
    stage_dir.mkdir(parents=True, exist_ok=True)
    exts = {".h", ".hh", ".hpp", ".inl", ".inc"}
    sources: dict[str, Path] = {}
    for root in (repo_root / "reference" / "tibsun" / "code", repo_root / "include"):
        if root.is_dir():
            for p in root.rglob("*"):
                if p.is_file() and p.suffix.lower() in exts:
                    sources[p.relative_to(root).as_posix()] = p

    # Remove stale headers no longer in either source root.
    for existing in list(stage_dir.rglob("*")):
        if existing.is_file() and existing.suffix.lower() in exts:
            rel = existing.relative_to(stage_dir).as_posix()
            if rel not in sources:
                existing.unlink()

    for rel, src in sources.items():
        write_if_changed(stage_dir / rel, src.read_bytes())


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo-root", type=Path, required=True)
    ap.add_argument("--gen-dir", type=Path, required=True)
    ap.add_argument("--headers-only", action="store_true")
    ap.add_argument("--with-asm", action="store_true")
    ap.add_argument("--with-bink-lib", action="store_true")
    args = ap.parse_args()

    repo_root = args.repo_root.resolve()
    gen_dir = args.gen_dir.resolve()
    gen_dir.mkdir(parents=True, exist_ok=True)

    sync_headers(repo_root, gen_dir / "include")
    if args.headers_only:
        return 0

    prepare_resources(repo_root, gen_dir / "resources")
    if args.with_bink_lib:
        generate_bink_lib(repo_root, gen_dir / "binkw32.lib")
    if args.with_asm:
        prepare_asm(repo_root, gen_dir / "asm")
    return 0


if __name__ == "__main__":
    sys.exit(main())
