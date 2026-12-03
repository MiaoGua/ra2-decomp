# SPDX-License-Identifier: MIT
"""Compile the game's Win32 resources with RC and CVTRES. Only the icon and cursor
families need binary inputs from the player's pinned executable.
"""
import struct
import subprocess
import tempfile
from pathlib import Path

import hybrid
import link_diag
import paths
from verify_vtable import VerifyError

# A group is an ICON or CURSOR declaration in gamemd.rc. RC assigns leaf IDs in encounter order.
FAMILIES = {(14, 93): "sun.ico", (14, 160): "checked.ico", (14, 161): "unchecked.ico",
            (14, 162): "greyed.ico", (12, 104): "pointer.cur"}
TEMPLATES = {4: "MENU", 5: "DIALOG", 16: "VERSIONINFO"}
LANG_EN_US = 0x0409


def resource_tree(section, rva):
    """Return numeric resource keys mapped to (offset, size) and the RC-owned placement intervals."""
    leaves, project = {}, []

    def walk(offset, key):
        *_, named, count = struct.unpack_from("<II4H", section, offset)
        if named:
            raise VerifyError("expected an ordinal-only resource tree")
        end = offset + 16 + 8 * count
        if end > len(section):
            raise VerifyError("truncated resource directory")
        if key and key[0] in TEMPLATES:
            project.append((offset, end - offset, f"{TEMPLATES[key[0]]} {key} directory"))
        for entry in range(offset + 16, end, 8):
            ident, dest = struct.unpack_from("<II", section, entry)
            child = key + (ident,)
            if not key and ident in TEMPLATES:
                project.append((entry, 8, f"{TEMPLATES[ident]} root entry"))
            if len(child) < 3:
                if not dest & 0x80000000:
                    raise VerifyError(f"expected a directory for {child}")
                walk(dest & 0x7fffffff, child)
            else:
                if dest & 0x80000000 or child in leaves:
                    raise VerifyError(f"invalid resource leaf {child}")
                addr, size, _, _ = struct.unpack_from("<IIII", section, dest)
                start = addr - rva
                if not 0 <= start <= start + size <= len(section):
                    raise VerifyError(f"resource payload {child} outside section")
                leaves[child] = start, size
                if key[0] in TEMPLATES:
                    label = f"{TEMPLATES[key[0]]} {ident:#06x}/{key[1]}"
                    project.extend([(dest, 16, label + " data entry"), (start, size, label)])

    walk(0, ())
    # CVTRES rounds each payload allocation in .rsrc$02 up to 8 bytes. Use the
    # next physical leaf (or the section end) to distinguish trailing padding
    # from unrelated bytes. resource_placement verifies the complete linked
    # section before publishing these intervals.
    next_start = len(section)
    for (typ, ident, lang), (start, size) in sorted(leaves.items(), key=lambda item: item[1][0], reverse=True):
        end = start + size
        pad = -end % 8
        if (typ in TEMPLATES and start % 8 == 0 and pad and end + pad == next_start
                and not any(section[end:next_start])):
            project.append((end, pad, f"{TEMPLATES[typ]} {lang:#06x}/{ident} CVTRES alignment"))
        next_start = start
    return leaves, sorted(project)


def family_file(groups, images, cursor=False):
    """Reconstruct an ICO or CUR input from its group and the referenced image leaves."""
    reserved, kind, count = struct.unpack_from("<HHH", groups)
    if reserved or kind != (2 if cursor else 1) or len(groups) != 6 + 14 * count:
        raise VerifyError("invalid icon/cursor group")
    head, body = bytearray(groups[:6]), bytearray()
    for pos in range(6, len(groups), 14):
        size, number = struct.unpack_from("<IH", groups, pos + 8)
        image = images[number]
        if len(image) != size:
            raise VerifyError(f"group size differs from image {number}")
        if cursor:
            # Group cursor heights include the AND mask. The image leaf starts with the hotspot.
            width, height = struct.unpack_from("<HH", groups, pos)
            if not (1 <= width <= 256 and 2 <= height <= 512 and height % 2 == 0) or size < 4:
                raise VerifyError("invalid cursor dimensions or hotspot")
            head += struct.pack("<BBBB", width % 256, height // 2 % 256, 0, 0) + image[:4]
            image = image[4:]
        else:
            head += groups[pos:pos + 8]
        head += struct.pack("<II", len(image), 6 + 16 * count + len(body))
        body += image
    return bytes(head + body)


def verify_records(records, section, leaves):
    """Check every ordinal record emitted by RC (including binary art) at its own type/ID/language."""
    seen = set()
    pos = 0
    while pos < len(records):
        if pos + 32 > len(records):
            raise VerifyError("truncated RC record")
        size, header, type_mark, typ, id_mark, ident, _, _, lang = struct.unpack_from("<II4HIHH", records, pos)
        if header != 32 or type_mark != 0xffff or id_mark != 0xffff or pos + header + size > len(records):
            raise VerifyError("invalid ordinal RC record")
        key = (typ, ident, lang)
        if pos or typ or ident or lang or size:   # RC starts a standard .res with an empty signature record.
            if key in seen or key not in leaves:
                raise VerifyError(f"duplicate or unexpected RC resource {key}")
            start, length = leaves[key]
            if length != size or section[start:start + length] != records[pos + header:pos + header + size]:
                raise VerifyError(f"RC payload differs for {key}")
            seen.add(key)
        pos = (pos + header + size + 3) & ~3
    if seen != leaves.keys():
        raise VerifyError(f"missing RC resources: {sorted(leaves.keys() - seen)}")


def build(retail, out):
    """Return the CVTRES object and (section offset, length, name) for the source-owned bytes."""
    out = Path(out).resolve()
    if paths.WORK.resolve() not in out.parents:
        raise ValueError("resource outputs must be under build/exelink/")
    base, size, _, _ = retail.by_name[".rsrc"]
    section = retail.fill(base, size)
    leaves, project = resource_tree(section, base - hybrid.IMAGE_BASE)
    out.mkdir(parents=True, exist_ok=True)
    target = out / "game_resources.obj"
    _, env = link_diag.toolenv()
    wp = link_diag.wine_path
    with tempfile.TemporaryDirectory(dir=out) as temp:
        work = Path(temp)
        env.update(TMP=wp(work), TEMP=wp(work))
        for (typ, ident), filename in FAMILIES.items():
            start, length = leaves[typ, ident, LANG_EN_US]
            image_type = 1 if typ == 12 else 3
            images = {i: section[o:o + n] for (t, i, lang), (o, n) in leaves.items()
                      if t == image_type and lang == LANG_EN_US}
            (work / filename).write_bytes(family_file(section[start:start + length], images, typ == 12))

        rc = paths.ROOT / "src/resources/gamemd.rc"
        res, obj = work / "game.res", work / "game.obj"
        subprocess.run(["wine", str(paths.BIN / "RC.EXE"), "/i", wp(paths.VC6 / "INCLUDE"), "/i", wp(work),
                        "/fo" + wp(res), wp(rc)], cwd=work, env=env, check=True)
        verify_records(res.read_bytes(), section, leaves)
        subprocess.run(["wine", str(paths.BIN / "CVTRES.EXE"), "/NOLOGO", "/MACHINE:IX86", "/READONLY",
                        "/OUT:" + wp(obj), wp(res)], cwd=work, env=env, check=True)
        obj.replace(target)
    return target, project
