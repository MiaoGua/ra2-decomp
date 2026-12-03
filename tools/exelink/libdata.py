# SPDX-License-Identifier: MIT
"""Place pinned data sections from VC6 archives in the source-data link."""

import bisect
from collections import defaultdict
import struct
from pathlib import Path

import coffgen
import crt_ident
import datasource
import pindata
from verify_vtable import parse_coff_bytes

CRT_SECTIONS = {".CRT$" + suffix for suffix in ("XCA", "XCZ", "XIA", "XIC", "XIY", "XIZ",
                                                 "XPA", "XPX", "XPZ", "XTA", "XTB", "XTZ")}
DATA_SECTIONS = {".data", ".rdata", ".rdata$r", ".xdata$x", ".bss"}
ARCHIVE_SECTIONS = DATA_SECTIONS | CRT_SECTIONS


def unique(values):
    return next(iter(values)) if len(values) == 1 else None


def section_flags(raw, number):
    return struct.unpack_from("<I", raw, 20 + (number - 1) * 40 + 36)[0]


def section_piece(owner, number, parsed, base, address, retail, regions):
    """Use the complete archive section, including addends. Verify each resolved DIR32 and all
    other bytes against the pinned image. An uninitialised section owns its stated extent."""
    raw, sections, symbols, _ = parsed
    sec = sections[number]
    size = sec["raw_size"]
    where = regions.locate(base, size)
    if not where or (where == "bss" and not sec["uninitialized"]):
        return None
    labels = sorted((s["value"], s["name"]) for s in symbols.values()
                    if s["section"] == number and s["storage_class"] in (coffgen.CLASS_EXTERNAL, coffgen.CLASS_STATIC)
                    and not s["name"].startswith(".") and s["value"] < size)
    if not labels or labels[0][0] != 0:
        labels.insert(0, (0, f"{owner}:{sec['name']}[{number}]"))
    relocs = []
    body = None
    if where == "file":
        body = bytes(size) if sec["uninitialized"] else bytes(raw[sec["raw_ptr"]:sec["raw_ptr"] + size])
        reference = retail.fill(base, size)
        linked = bytearray(body)
        end = 0
        for off, index, kind in sorted(sec["relocs"]):
            if kind != coffgen.REL_DIR32 or off < end or off + 4 > size:
                return None
            addend, = struct.unpack_from("<I", body, off)
            expected = (struct.unpack_from("<I", reference, off)[0] - addend) & 0xFFFFFFFF
            target = address(index, expected)
            if target is None:
                return None
            struct.pack_into("<I", linked, off, (target + addend) & 0xFFFFFFFF)
            relocs.append((off, pindata.pin_name(symbols[index]["name"], target), kind))
            end = off + 4
        if linked != reference:
            return None
    flags = section_flags(raw, number)
    keys = tuple((s["name"], s["value"]) for s in symbols.values()
                 if s["section"] == number and s["storage_class"] == coffgen.CLASS_EXTERNAL)
    return {"_comdat": (sec["name"], flags, keys) if flags & coffgen.SCN_LNK_COMDAT and keys else None,
            "section": sec["name"], "align": datasource.coff_alignment(flags), "object": owner, "origin": "library", "va": base, "size": size,
            "data": body, "relocs": relocs,
            "names": [name for _, name in labels], "offsets": [off for off, _ in labels],
            "region": where, "kind": "bss" if where == "bss" else "global"}


def available(candidates, placed, *, rejected_extents=()):
    """Keep only previously unclaimed extents. Two competing archive definitions are ambiguous."""
    intervals = sorted((p["va"], p["va"] + p["size"]) for p in placed)
    starts = [lo for lo, _ in intervals]
    high = []
    for _, end in intervals:
        high.append(max(end, high[-1] if high else end))
    # Equivalent COMDATs count once. Keep all member identities until checking inferred
    # dependencies: two tables can each name their own archive copy of a pooled definition.
    groups, duplicates = [], {}
    for p in candidates:
        if p.get("_comdat"):
            key = (p["_comdat"], p["va"], p["size"], p["region"], p["align"], p["data"],
                   tuple((off, datasource.pin_address(name), kind) for off, name, kind in p["relocs"]))
            if key in duplicates:
                duplicates[key].append(p)
                continue
            duplicates[key] = group = [p]
        else:
            group = [p]
        groups.append(group)
    ordered = sorted(groups, key=lambda group: group[0]["va"])
    out = []
    previous_end = 0
    for i, group in enumerate(ordered):
        p = group[0]
        start, end = p["va"], p["va"] + p["size"]
        j = bisect.bisect_left(starts, end)
        if (not j or high[j - 1] <= start) and previous_end <= start and (
                i + 1 == len(ordered) or ordered[i + 1][0]["va"] >= end):
            out.append(group)
        previous_end = max(previous_end, end)
    # An inferred target must survive placement. A pooled literal already placed by the
    # project's object also suffices if its name, extent, bytes and relocations agree.
    # A previous link can reveal a misplaced table or leaf. Remove failures before testing
    # dependencies, including a project literal the previous link rejected.
    rejected_extents = set(rejected_extents)
    out = [g for g in out if (g[0]["va"], g[0]["size"]) not in rejected_extents]
    ids = {(p["object"], p["va"], p["size"]) for g in out for p in g}
    by_extent = {(p["va"], p["size"]): p for p in placed if (p["va"], p["size"]) not in rejected_extents}
    for leaf in candidates:
        other = by_extent.get((leaf["va"], leaf["size"]))
        if "_tables" not in leaf or not other or "data" not in other or other.get("origin", "project") != "project":
            continue
        if (leaf["region"] == other["region"] and leaf["data"] == other["data"]
                and leaf["relocs"] == other["relocs"]
                and set(zip(leaf["names"], leaf["offsets"])).intersection(zip(other["names"], other["offsets"]))):
            ids.add((leaf["object"], leaf["va"], leaf["size"]))
    roots = {(p["object"], p["va"]) for group in out for p in group
             if "_tables" not in p and p.get("_needs", set()) <= ids}
    result = []
    for group in out:
        for p in group:
            if (p["object"], p["va"]) in roots or not roots.isdisjoint(p.get("_tables", set())):
                result.append({k: v for k, v in p.items() if k not in ("_tables", "_needs", "_comdat")})
                break
    return result


def common_piece(owner, symbol, va, regions):
    size = symbol["value"]
    if (symbol["section"] == 0 and symbol["storage_class"] == coffgen.CLASS_EXTERNAL and size
            and regions.locate(va, size) == "bss"):
        return {"object": owner, "origin": "library", "va": va, "size": size, "data": None, "relocs": [],
                "align": datasource.common_alignment(size), "names": [symbol["name"]], "offsets": [0],
                "region": "bss", "kind": "bss"}
    return None


def relocated_base(raw, number, sec, known, retail):
    """A used member's ordinary pointer table can be unreferenced. Independently link
    its full body using known targets and accept only a unique file-backed occurrence."""
    flags = section_flags(raw, number)
    if flags & coffgen.SCN_LNK_COMDAT or sec["name"] not in (".data", ".rdata") or not sec["relocs"]:
        return None
    body = bytearray(raw[sec["raw_ptr"]:sec["raw_ptr"] + sec["raw_size"]])
    end = 0
    for off, idx, kind in sorted(sec["relocs"]):
        if kind != coffgen.REL_DIR32 or idx not in known or off < end or off + 4 > len(body):
            return None
        addend, = struct.unpack_from("<I", body, off)
        struct.pack_into("<I", body, off, (known[idx] + addend) & 0xFFFFFFFF)
        end = off + 4
    hits = retail.search(body)
    lo, size, _, rawsize = retail.by_name[sec["name"]]
    if len(hits) == 1 and lo <= hits[0] and hits[0] + len(body) <= lo + min(size, rawsize):
        return hits[0]
    return None


def crt_base(raw, number, sec, symbols, code_bases, external, retail):
    """The startup code pins the bounds of each CRT callback table. A registration must
    point to the member's placed code and occur exactly once inside its own table."""
    if sec["raw_size"] != 4 or sec["uninitialized"]:
        return None
    table, suffix = sec["name"][-3:-1].lower(), sec["name"][-1].lower()
    first, last = (unique(external(f"___{table}_{end}")) for end in ("a", "z"))
    data, vsize, _, rawsize = retail.by_name[".data"]
    if (first is None or last is None or not data <= first < last <= data + min(vsize, rawsize) - 4
            or first % 4 or last % 4):
        return None
    if suffix in ("a", "z"):
        name = f"___{table}_{suffix}"
        if not sec["relocs"] and any(s["name"] == name and s["section"] == number and not s["value"]
                                     and s["storage_class"] == coffgen.CLASS_EXTERNAL for s in symbols.values()):
            return first if suffix == "a" else last
        return None
    if len(sec["relocs"]) != 1:
        return None
    offset, index, kind = sec["relocs"][0]
    target = symbols.get(index)
    if offset or kind != coffgen.REL_DIR32 or not target or target["section"] not in code_bases:
        return None
    addend, = struct.unpack_from("<I", raw, sec["raw_ptr"])
    func = code_bases[target["section"]] + target["value"] + addend
    slots = struct.iter_unpack("<I", retail.fill(first + 4, last - first - 4))
    return unique({first + 4 + 4 * i for i, (value,) in enumerate(slots) if value == func})


def member_pieces(owner, parsed, local, code_bases, external, retail, regions, code_leaf=None):
    raw, sections, symbols, auxiliary = parsed
    bases = defaultdict(set)
    known, conflicting = {}, set()
    for idx, symbol in symbols.items():
        values = set(external(symbol["name"])) if symbol["storage_class"] == coffgen.CLASS_EXTERNAL else set()
        values.update(local.get(idx, ()))
        if len(values) > 1:
            conflicting.add(idx)
        elif values:
            known[idx] = unique(values)
        if symbol["section"] > 0 and values:
            bases[symbol["section"]].update(va - symbol["value"] for va in values)
    for n, va in code_bases.items():
        bases[n].add(va)
    base = {n: unique(values) for n, values in bases.items()}
    candidates = []
    leaves = {}
    inferred = defaultdict(set)
    parents = []

    def prove(n, va, children, visiting):
        """Walk the used member's DIR32 graph from a pinned root. Every inferred descendant
        must verify in full, and its own COFF extent must survive overlap checks."""
        if n in visiting:
            return None

        def target(idx, expected):
            if idx not in symbols:
                return None
            symbol = symbols[idx]
            if symbol["storage_class"] == coffgen.CLASS_WEAK_EXTERNAL:
                # The external name takes precedence; otherwise follow COFF's actual default index.
                observed = external(symbol["name"])
                if observed:
                    return unique(observed)
                record = auxiliary.get(idx + 1)
                if not record:
                    return None
                default, search = struct.unpack_from("<II", record)
                if search not in (1, 2, 3) or default not in symbols:
                    return None
                idx, symbol = default, symbols[default]
            sn = symbol["section"]
            if sn in code_bases:
                # Foldable archive functions can have several observed VAs. The original
                # member's own code references or its placed section anchor the target.
                observed = unique(local.get(idx, set()))
                if observed == expected:
                    return observed
                return code_bases[sn] + symbol["value"]
            if idx in conflicting:
                return None
            if sn in base:
                return base[sn] + symbol["value"] if base[sn] is not None else None
            if idx in known:
                return known[idx]
            if not code_bases:
                return None
            if sn == 0:
                leaf = common_piece(owner, symbol, expected, regions)
                if leaf is None:
                    if code_leaf and symbol["storage_class"] == coffgen.CLASS_EXTERNAL and not symbol["value"]:
                        return code_leaf(symbol["name"], expected)
                    return None
                key = ("common", idx)
            elif sn in sections and sections[sn]["raw_size"] and sections[sn]["name"] in DATA_SECTIONS:
                key = ("section", sn)
                leaf_va = expected - symbol["value"]
                leaf = children.get((key, leaf_va))
                if leaf is None:
                    leaf = prove(sn, leaf_va, children, visiting | {n})
                if leaf is None:
                    return None
            else:
                return None
            children[key, leaf["va"]] = leaf
            return expected

        return section_piece(owner, n, parsed, va, target, retail, regions)

    for n, sec in sections.items():
        if sec["name"] not in ARCHIVE_SECTIONS or not sec["raw_size"]:
            continue
        va = base.get(n)
        if sec["name"] in CRT_SECTIONS:
            va = crt_base(raw, n, sec, symbols, code_bases, external, retail)
            if n in base and va != base[n]:
                continue
        elif n not in base and code_bases:
            va = relocated_base(raw, n, sec, known, retail)
        if va is None:
            continue
        children = {}
        piece = prove(n, va, children, set())
        if piece:
            parents.append((piece, children))
            for key, va in children:
                inferred[key].add(va)
    for piece, children in parents:
        if all(len(inferred[key]) == 1 for key, va in children):
            if children:
                piece["_needs"] = {(c["object"], c["va"], c["size"]) for c in children.values()}
            candidates.append(piece)
            for key, child in children.items():
                leaves.setdefault(key, child).setdefault("_tables", set()).add((owner, piece["va"]))
    if code_bases:
        for idx, va in known.items():
            common = common_piece(owner, symbols[idx], va, regions)
            if common:
                leaves[("common", idx), va] = common
    return candidates + list(leaves.values())


def member_pins(parsed, pins, sites):
    """Keep all observed addresses for the original symbol index, including site-specific conflicts."""
    _, sections, symbols, _ = parsed
    result = defaultdict(set)

    def observe(index, pin):
        if index in symbols and pin[0] == symbols[index]["name"]:
            result[index].add(pin[1])

    for index, pin in pins.items():
        observe(index, pin)
    if sites:
        for n, sec in sections.items():
            for off, idx, _ in sec["relocs"]:
                if (n, off) in sites:
                    observe(idx, sites[n, off])
    return result


def empty_data_alignment(pieces, member_code, empty):
    """An active archive member with an empty .data still aligns LINK's cursor.

    Bound a run of data-only members by two placed code-bearing members of the same
    library. Every anchored contribution in that run must fit in order with its own
    alignment, with exactly one transition requiring the intervening empty section.
    The hybrid link emits this alignment and independently checks its zero bytes.
    """
    data = sorted(pieces, key=lambda p: p["va"])
    anchor = None
    for i, right in enumerate(data):
        if right.get("section") != ".data" or right["object"] not in member_code:
            continue
        start, anchor = anchor, i
        if start is None:
            continue
        left = data[start]
        lib, _, lo = member_code[left["object"]]
        other, hi, _ = member_code[right["object"]]
        if lib != other or lo >= hi:
            continue
        if any(p.get("section") != ".data" or not p["object"].startswith(lib + "(") for p in data[start:i + 1]):
            continue
        missing = []
        for prev, item in zip(data[start:i], data[start + 1:i + 1]):
            end = prev["va"] + prev["size"]
            if (end + item["align"] - 1) & -item["align"] != item["va"]:
                missing.append((end, item))
        if len(missing) != 1:
            continue
        end, item = missing[0]
        # Only members known to lie wholly inside this window count. Equal alignments
        # coalesce naturally; multiple empty sections within the window need no bytes.
        matches = [(align, owner) for owner, align in empty.items()
                   if member_code[owner][0] == lib and lo < member_code[owner][1]
                   and member_code[owner][2] < hi and align > item["align"]
                   and end < item["va"] and (end + align - 1) & -align == item["va"]]
        if matches:
            align, owner = max(matches, key=lambda pair: (pair[0], -member_code[pair[1]][1]))
            item["align"] = align
            item["alignment_owner"] = "LINK alignment from " + owner + " before " + item["names"][0]


def placements(libdir, layout, tail_pins, resolver, retail, regions, placed, *, tail_sites=None, rejected_extents=(),
               code_leaves=None):
    """Archive data with addresses established by code references or symbol bindings.

    Tail pins are indexed by the symbol indices of the actual member copies used by taillink.
    Only external names cross object boundaries. For a section all anchored symbols must agree
    on its base. A local relocation can then resolve by its offset in another pinned section.
    This also finds data-only archive members, such as UUID.LIB's individual interface IDs.
    code_leaves optionally receives (name, VA) -> original code bytes. Only retained
    pieces' relocations may use those observations for code placement.
    """
    pins = {path.name: table for path, table in tail_pins.items()}
    sites = {path.name: table for path, table in (tail_sites or {}).items()}
    code = defaultdict(dict)
    for s in layout["sections"]:
        code[s["library"], s["member_index"], s["member"]][s["section"]] = int(s["addr"], 16)
    external = defaultdict(set)
    members = []
    member_code, empty = {}, {}
    strong = set()
    code_definitions = defaultdict(set)
    for lib in [*crt_ident.LIBS, "UUID.LIB"]:
        for index, (name, raw) in enumerate(crt_ident.archive_members(libdir / lib)):
            if raw[:2] != b"L\x01":    # linker directives and short-import pseudo-objects have no data
                continue
            parsed = parse_coff_bytes(raw)
            _, sections, symbols, _ = parsed
            code_bases = code.get((lib, index, name), {})
            copy = f"{Path(lib).stem.lower()}_{index:04d}.obj"
            local = member_pins(parsed, pins.get(copy, {}), sites.get(copy, {})) if code_bases else {}
            for idx, addresses in local.items():
                s = symbols[idx]
                if s["storage_class"] == coffgen.CLASS_EXTERNAL:
                    external[s["name"]].update(addresses)
            plain_names = set()
            for s in symbols.values():
                sn = s["section"]
                if s["storage_class"] != coffgen.CLASS_EXTERNAL or sn not in sections:
                    continue
                sec = sections[sn]
                flags = section_flags(raw, sn)
                if not flags & coffgen.SCN_LNK_COMDAT:
                    plain_names.add(s["name"])
                if sec["name"] == ".text" and s["value"] == 0:
                    # A pinned table may be the only reference to a small archive function.
                    # Accept a hint from its DIR32 only with a unique complete relocation-free body.
                    body = (raw[sec["raw_ptr"]:sec["raw_ptr"] + sec["raw_size"]]
                            if not sec["relocs"] and sec["raw_size"] and not sec["uninitialized"] else None)
                    code_definitions[s["name"]].add(body)
                if sn in code_bases:
                    external[s["name"]].add(code_bases[sn] + s["value"])
            owner = f"{lib}({name})"
            if code_bases or any(sec["name"] in ARCHIVE_SECTIONS and sec["raw_size"] for sec in sections.values()):
                members.append((owner, parsed, local, code_bases, plain_names))
            if code_bases:
                strong.update(plain_names)
                member_code[owner] = lib, min(code_bases.values()), max(code_bases.values())
                data = [(sec["raw_size"], section_flags(raw, sn)) for sn, sec in sections.items()
                        if sec["name"] == ".data"]
                if data and all(not size and not flags & coffgen.SCN_LNK_COMDAT for size, flags in data):
                    empty[owner] = max(datasource.coff_alignment(flags) for _, flags in data)

    def external_addresses(name):
        observed = external.get(name, set())
        bound = resolver.address(name)
        return observed if bound is None else observed | {bound}

    def code_leaf(name, va):
        body = unique(code_definitions.get(name, set()))
        lo, size, _, _ = retail.by_name[".text"]
        if body and lo <= va and va + len(body) <= lo + size and retail.fill(va, len(body)) == body:
            if code_leaves is not None:
                code_leaves[name, va] = body
            return va
        return None

    candidates = []
    for owner, parsed, local, code_bases, plain_names in members:
        # A second startup variant defining the same strong externals cannot be linked
        # alongside the member whose code is actually present. Its data is no competing claim.
        if not code_bases and not strong.isdisjoint(plain_names):
            continue
        candidates.extend(member_pieces(owner, parsed, local, code_bases, external_addresses, retail, regions, code_leaf))
    result = available(candidates, placed, rejected_extents=rejected_extents)
    empty_data_alignment([*placed, *result], member_code, empty)
    return result
