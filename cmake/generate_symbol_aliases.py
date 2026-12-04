#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 ra2-decomp contributors
"""Generate an x86 COFF .drectve object containing /ALTERNATENAME link directives.

In the decompiled codebase, some caller translation units declare external C++
functions or globals under a YRpp or caller-local name/type that resolves to
the exact same start virtual address as a canonical symbol defined in another
translation unit (with VC6 'G' vs modern MSVC '_W' wchar_t mangling).

Emitting a COFF .drectve object avoids Windows 32 KB command-line limits when
CMake's vs_link_exe wrapper expands @response files.
"""

from __future__ import annotations

import argparse
from collections import defaultdict
import csv
from pathlib import Path
import struct
import subprocess
import sys


IMAGE_FILE_MACHINE_I386 = 0x014C
# IMAGE_SCN_LNK_INFO (0x200) | IMAGE_SCN_LNK_REMOVE (0x800) | IMAGE_SCN_ALIGN_1BYTES (0x100000)
DRECTVE_CHARACTERISTICS = 0x00100A00

# Explicit 0-offset aliases for consolidated geometry.h selectany constants and
# ABI-compatible function/global aliases not listed in data/*.csv.
EXPLICIT_ALIASES: dict[str, str] = {
    # Const vs non-const wide empty string array view
    "?MP_EmptyWideString@@3QB_WB": "?MP_EmptyWideString@@3PA_WA",
    # Per-TU geometry.h constant aliases consolidated via __declspec(selectany)
    "?Bldg_CellCenterCoord@@3V?$TPoint3D@H@@A": "?CELL_CENTER_COORD@@3VCoord@@B",
    "?UICmd_CellCenterCoord@@3VCoord@@A": "?CELL_CENTER_COORD@@3VCoord@@B",
    "?Bldg_CellNone@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?Bullet_CellNone@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?House_CellNone@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?Ion_CellNone@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?Radar_NoEventCell@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?TAction_CellNone@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?TAction_TeamStormCellNone@@3HA": "?CELL_NONE@@3VCell@@B",
    "?UICmd_NoCell@@3VCell@@A": "?CELL_NONE@@3VCell@@B",
    "?Bldg_CoordNone@@3VPoint2D@@A": "?COORD_NONE@@3VCoord@@B",
    "?Ion_CoordNone@@3VCoord@@A": "?COORD_NONE@@3VCoord@@B",
    "?Techno_CoordNone@@3VCoord@@A": "?COORD_NONE@@3VCoord@@B",
    "?UICmd_NoCoord@@3VCoord@@A": "?COORD_NONE@@3VCoord@@B",
    "?Bullet_LevelLeptonHeight@@3HA": "?LEVEL_LEPTON_H@@3HB",
    "?Ion_LevelLeptonHeight@@3HA": "?LEVEL_LEPTON_H@@3HB",
    "?Map_LeptonsPerLevel@@3HA": "?LEVEL_LEPTON_H@@3HB",
    "?ObjType_LevelLeptonHeight@@3HA": "?LEVEL_LEPTON_H@@3HB",
    "?Foot_BridgeLeptonHeight@@3HA": "?BRIDGE_LEPTON_HEIGHT@@3HB",
    "?Inf_BridgeLeptonHeight@@3HA": "?BRIDGE_LEPTON_HEIGHT@@3HB",
    "?Ion_BridgeLeptonHeight@@3HA": "?BRIDGE_LEPTON_HEIGHT@@3HB",
    "?DiskLaser_RadiansPerDegree@@3NB": "?ONE_RAD@@3NB",
}


def vc6_mangle_norm(sym: str) -> str:
    """Normalize modern MSVC built-in wchar_t ('_W') to VC6 unsigned short ('G')."""
    return sym.replace("_W", "G")


def qualified(sym: str) -> str:
    if sym.startswith(("??0", "??1")):
        scopes = sym[3:].split("@@", 1)[0].split("@")
        return "::".join(reversed(scopes)) + "::" + ("~" if sym[2] == "1" else "") + scopes[0]
    if sym.startswith("??"):
        return sym
    if sym.startswith("?"):
        parts = sym[1:].split("@@", 1)[0].split("@")
        return "::".join(reversed(parts[1:])) + ("::" if len(parts) > 1 else "") + parts[0]
    return (sym[1:] if sym[:1] in ("_", "@") else sym).split("@", 1)[0]


def build_drectve_coff_obj(directives: list[str]) -> bytes:
    raw = (" " + " ".join(directives) + " ").encode("ascii") if directives else b" "
    sym_table_off = 20 + 40 + len(raw)
    file_hdr = struct.pack("<HHIIIHH", IMAGE_FILE_MACHINE_I386, 1, 0, sym_table_off, 1, 0, 0)
    sec_hdr = struct.pack(
        "<8sIIIIIIHHI",
        b".drectve",
        0,
        0,
        len(raw),
        20 + 40,
        0,
        0,
        0,
        0,
        DRECTVE_CHARACTERISTICS,
    )
    # Mark this linker-directive object SafeSEH-compatible via @feat.00 = 1.
    safeseh_sym = struct.pack("<8sIhHBB", b"@feat.00", 1, -1, 0, 3, 0)
    str_table = struct.pack("<I", 4)
    return file_hdr + sec_hdr + raw + safeseh_sym + str_table


def ensure_yrpp_symbols_csv(repo_root: Path) -> None:
    symbols_csv = repo_root / "data" / "symbols.csv"
    yrpp_dir = repo_root / "reference" / "YRpp"
    script = repo_root / "tools" / "yrpp_symbols.py"
    if not symbols_csv.is_file() and yrpp_dir.is_dir() and script.is_file():
        subprocess.run([sys.executable, str(script)], cwd=str(repo_root), check=True)


def load_va_tables(repo_root: Path):
    sym_to_va: dict[str, set[int]] = defaultdict(set)
    va_to_syms: dict[int, set[str]] = defaultdict(set)
    va_to_names: dict[int, set[str]] = defaultdict(set)
    name_to_va: dict[str, set[int]] = defaultdict(set)

    csv_names = (
        "manifest.csv",
        "progress.csv",
        "names.csv",
        "symbols.csv",
        "yrpp_names.csv",
        "library.csv",
    )
    for fn in csv_names:
        path = repo_root / "data" / fn
        if not path.is_file():
            continue
        with path.open(encoding="utf-8", errors="ignore") as f:
            for row in csv.DictReader(f):
                sym = (row.get("symbol") or "").strip()
                nm = (row.get("name") or "").strip()
                addr = (row.get("address") or "").strip()
                if not addr:
                    continue
                va = int(addr, 16)
                if sym:
                    if "::" in sym and sym.startswith("src/"):
                        sym = sym.split("::", 1)[1]
                    sym_to_va[sym].add(va)
                    va_to_syms[va].add(sym)
                if nm:
                    name_to_va[nm].add(va)
                    va_to_names[va].add(nm)

    return sym_to_va, va_to_syms, va_to_names, name_to_va


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--repo-root", type=Path, required=True)
    ap.add_argument("--obj-list", type=Path)
    ap.add_argument("--empty", action="store_true", help="Write minimal empty .drectve COFF object")
    ap.add_argument("--output", type=Path, required=True)
    args = ap.parse_args()

    if args.empty:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        if not args.output.is_file():
            args.output.write_bytes(build_drectve_coff_obj([]))
        return 0

    if not args.obj_list:
        ap.error("--obj-list is required unless --empty is specified")

    repo_root = args.repo_root.resolve()
    sys.path.insert(0, str(repo_root / "tools" / "exelink"))
    import coffgen  # type: ignore

    ensure_yrpp_symbols_csv(repo_root)
    sym_to_va, va_to_syms, va_to_names, name_to_va = load_va_tables(repo_root)

    defined_ext: set[str] = set()
    undefined_ext: set[str] = set()
    defined_by_vc6norm: dict[str, list[str]] = defaultdict(list)
    defined_by_qname: dict[str, list[str]] = defaultdict(list)

    obj_paths = [
        Path(line.strip())
        for line in args.obj_list.read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]
    for obj_path in obj_paths:
        if not obj_path.is_file():
            continue
        data = obj_path.read_bytes()
        for _, name, val, sec, scl, _ in coffgen.read_symbols(data):
            if scl != 2:  # IMAGE_SYM_CLASS_EXTERNAL
                continue
            if sec > 0 or val > 0:
                if name not in defined_ext:
                    defined_ext.add(name)
                    defined_by_vc6norm[vc6_mangle_norm(name)].append(name)
                    defined_by_qname[qualified(name)].append(name)
            else:
                undefined_ext.add(name)

    unresolved = sorted(undefined_ext - defined_ext)
    aliases: list[str] = []

    for sym in unresolved:
        # Only alias C++ mangled symbols ('?...'), never CRT or Win32 DLL C imports.
        if not sym.startswith("?"):
            continue

        explicit_target = EXPLICIT_ALIASES.get(sym)
        if explicit_target and explicit_target in defined_ext:
            aliases.append(f"/ALTERNATENAME:{sym}={explicit_target}")
            continue

        vnorm = vc6_mangle_norm(sym)
        qname = qualified(sym)
        vas = set(sym_to_va.get(sym, set())) | set(sym_to_va.get(vnorm, set()))
        if not vas and len(name_to_va.get(qname, set())) == 1:
            vas = set(name_to_va[qname])
        if not vas:
            continue

        providers: set[str] = set()
        for va in vas:
            for cand in va_to_syms[va]:
                if cand in defined_ext and cand != sym and "_Thunk@@" not in cand:
                    providers.add(cand)
                for mod_cand in defined_by_vc6norm.get(cand, ()):
                    if mod_cand != sym and "_Thunk@@" not in mod_cand:
                        providers.add(mod_cand)

        if not providers:
            for va in vas:
                for nm in va_to_names[va]:
                    cands = defined_by_qname.get(nm, ())
                    if len(cands) == 1 and cands[0] != sym and "_Thunk@@" not in cands[0]:
                        providers.add(cands[0])

        if len(providers) == 1:
            target = next(iter(providers))
            aliases.append(f"/ALTERNATENAME:{sym}={target}")

    blob = build_drectve_coff_obj(aliases)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.output.is_file() or args.output.read_bytes() != blob:
        args.output.write_bytes(blob)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
