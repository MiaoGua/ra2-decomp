# SPDX-License-Identifier: MIT
"""Assemble reconstructed inline methods with the project's VC6 /O2 /Gy function padding."""

import csv
from functools import lru_cache
from pathlib import Path
import re
import subprocess
import tempfile

import check


@lru_cache(maxsize=1)
def inline_methods():
    # The reconstruction ledger distinguishes C++ inline assembly from standalone ASM.
    with check.APPROVED.open(newline="") as f:
        return {int(r["address"], 16) for r in csv.DictReader(f)
                if r["source"] == "the exe (C prologue and inline asm)"}


def end_padded(text, symbol):
    """Give the standalone proc the trailing NOPs that C2 emits under /O2 /Gy."""
    endp = re.compile(r"^([ \t]*" + re.escape(symbol) + r"[ \t]+endp\b[^\n]*)$", re.I | re.M)
    # ML's ALIGN in code emits multi-byte instructions. Use the current location
    # so the assembler itself determines the number of single-byte C2 NOPs.
    text, count = endp.subn(r"\1\n\tdb (-($ - " + symbol + r") AND 15) dup (90h)", text)
    if count != 1:
        raise ValueError(f"expected one ENDP for {symbol}")
    return text


def assemble(src, out):
    obj, log = check.assemble_source(src, out)
    if obj is None or not check.is_reconstructed(src):
        return obj, log
    markers = check.annotations(src)
    if not any(va in inline_methods() for va, _ in markers):
        return obj, log
    if len(markers) != 1 or not markers[0][1].startswith("=?"):
        raise ValueError(f"{src}: expected a single reconstructed C++ inline method")
    text = end_padded(src.read_text(encoding="latin-1"), markers[0][1][1:])
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        source = Path(tmp) / src.name
        source.write_text(text, encoding="latin-1")
        out.unlink()  # A failed second assembly must not leave the unpadded object in the build index.
        proc = subprocess.run([str(check.ROOT / "tools/wml"), *check.ASM_FLAGS, f"/Fo{check.winpath(out)}",
                               check.winpath(source)], capture_output=True, text=True, cwd=src.parent)
    if proc.returncode != 0:
        out.unlink(missing_ok=True)
    return (out if out.is_file() else None), proc.stdout + proc.stderr
