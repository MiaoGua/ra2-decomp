#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Link the whole executable from the project's objects, at the original's addresses.

Three levels, each a superset of the last:

  (default)       address-faithful stub link: every object from build.py, a stub object
                  (stubgen.py: one 0xCC COMDAT per function no matched row provides, sized
                  from the function map, zero-filled data), the toolchain's LIBCMT, COMSUPP,
                  LIBCPMT and import libraries and a binkw32.lib written by implib.py, with an
                  /ORDER file that lays .text out in the original's order. No /FORCE: every
                  external must resolve. mapcheck.py then compares each matched function's
                  linked address with the manifest. The image does not run (stubs are int3).
  --hybrid        a runnable image: unmatched code, gaps and the unidentified end of .text take
                  the original's bytes, a matched body that differs from them gives its slot
                  back, and a data object (hybrid.py) supplies .rdata, .data (with the .bss
                  extent), the import tables and .rsrc at their original addresses. Every
                  reference in matched code is pinned to the address the original uses
                  (pindata.py) and the library tail is laid out as the original's
                  (taillink.py). compare_image.py then compares every section with the
                  original and counts the bytes that come from source.
  --source-data   (with --hybrid) data the objects define at a known address and whose
                  compiled contents and relocation targets equal the original's come from the
                  objects (datasource.py); --search-literals also places string and float
                  literals with no known address where the original holds exactly their bytes.
                  The source-data link also places verified data sections, import records and
                  import thunks from the VC6 archives and the generated Bink import library.
  --source-resources   (with --hybrid) compile the Win32 resource script with RC and CVTRES.
                  Binary artwork comes from the player's executable at build time.

The original's bytes are read from build/exelink/gamemd_1001.exe (prepare.py) while linking;
everything written goes under build/exelink/, which git ignores. Never commit its outputs.

Usage:
  uv run tools/exelink/prepare.py && uv run tools/exelink/build.py
  uv run tools/exelink/link.py [--hybrid [--source-data [--search-literals]] [--source-resources]] [--out DIR]
"""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths  # noqa: E402

os.environ.setdefault("GAMEMD_BINARY", str(paths.RETAIL))

import compare_image  # noqa: E402
import datasource  # noqa: E402
import hybrid as hybrid_module  # noqa: E402
import idata  # noqa: E402
import import_thunks  # noqa: E402
import implib  # noqa: E402
import link_diag  # noqa: E402
import mapcheck  # noqa: E402
import pindata  # noqa: E402
import rsrc_pack  # noqa: E402
import stubgen  # noqa: E402
import taillink  # noqa: E402

TOOL_LIBS = link_diag.TOOL_LIBS + ["OLDNAMES.LIB", "UUID.LIB"]
IMPORT_LIBS = link_diag.IMPORT_LIBS
# Native library link order. The source-data link orders verified COFF thunks
# individually using the prepared layout, including imports before 0x7C8962.
EARLY_IMPORT_LIBS = ["WSOCK32.LIB", "DDRAW.LIB", "DSOUND.LIB", "VERSION.LIB", "IMM32.LIB"]
LATE_IMPORT_LIBS = ["KERNEL32.LIB", "OLEAUT32.LIB"]
# /OPT:REF discards unreferenced code. Every ordered entry is rooted by an anchor
# table or /INCLUDE so its position survives. /OPT:NOICF: the original keeps identical bodies at separate addresses,
# and folding would merge the equal-sized 0xCC stubs.
LINK_FLAGS = ["/NOLOGO", "/SUBSYSTEM:WINDOWS", "/FIXED", "/BASE:0x400000", "/INCREMENTAL:NO",
              "/OPT:REF", "/OPT:NOICF", "/MACHINE:IX86"]
MAX_ROUNDS = 4


def library_order(bink):
    rest = [l for l in IMPORT_LIBS if l not in EARLY_IMPORT_LIBS + LATE_IMPORT_LIBS]
    return EARLY_IMPORT_LIBS + TOOL_LIBS + LATE_IMPORT_LIBS + rest + [bink]


def library_symbols(extra=()):
    names = set()
    for lib in TOOL_LIBS + IMPORT_LIBS:
        path = paths.LIBDIR / lib
        if path.is_file():
            names |= link_diag.archive_symbols(path)
    for path in extra:
        names |= link_diag.archive_symbols(path)
    return names


def link(objects, libs, out, includes=()):
    _, env = link_diag.toolenv()
    wp = link_diag.wine_path
    rsp = out / "link.rsp"
    lines = LINK_FLAGS + ["/ORDER:@" + wp(out / "stubs/order.txt"), "/OUT:" + wp(out / "image.exe"),
                          "/MAP:" + wp(out / "image.map")]
    lines += [f"/INCLUDE:{n}" for n in includes]
    lines += [f'"{wp(o)}"' for o in objects] + [f'"{wp(l)}"' if "/" in str(l) else l for l in libs]
    rsp.write_text("\r\n".join(lines) + "\r\n", encoding="latin-1")
    proc = subprocess.run(["wine", str(paths.BIN / "LINK.EXE"), "@" + wp(rsp)], env=env,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log = proc.stdout.decode("latin-1")
    (out / "link.log").write_text(log, encoding="latin-1")
    return proc.returncode, log


def load_manifest():
    return json.loads(paths.MANIFEST.read_text())


def equal_rows(objdir, index, manifest, retail):
    """The manifest rows whose compiled bytes equal the original's here: only those say where their
    references point (a body that differs, from another compiler setup or a stale object, would
    derive nonsense addresses from its relocation sites)."""
    from verify_vtable import VerifyError, parse_coff
    tu = {o["source"]: objdir / o["object"] for o in index["objects"]}
    parsed, out = {}, []
    for row in manifest:
        path = tu.get(row["tu"])
        if path is not None and path not in parsed:
            try:
                parsed[path] = parse_coff(path)
            except VerifyError:
                parsed[path] = None
        if path is None or parsed[path] is None or hybrid_module.function_matches(
                parsed[path], row["sym"], int(row["addr"], 16), int(row["len"], 16), retail) is not False:
            out.append(row)
    return out


def resource_placement(retail, sections, resource_ranges):
    """Attribute the linked resource section only after checking its address, extent and contents."""
    start, size, _, _ = retail.by_name[".rsrc"]
    expected = (".rsrc", start, size, retail.fill(start, size))
    if [s for s in sections if s[0] == ".rsrc"] != [expected]:
        raise ValueError("linked .rsrc differs from retail in address, extent or bytes")

    pieces = []
    cursor = 0
    for offset, length, origin, name in sorted(resource_ranges):
        if offset != cursor or length <= 0 or offset + length > size or origin not in ("project", "art"):
            raise ValueError(f"invalid compiled resource range {offset:#x}+{length:#x} ({origin})")
        pieces.append([".rsrc", start + offset, length, origin, name])
        cursor = offset + length
    if cursor != size:
        raise ValueError("incomplete compiled resource attribution")
    return pieces


def sections_match(sections, retail):
    """Check section membership, addresses, virtual extents and every file-backed byte."""
    if len(sections) != len(retail.by_name) or {s[0] for s in sections} != set(retail.by_name):
        return False
    for name, va, size, data in sections:
        start, vsize, _, rawsize = retail.by_name[name]
        if (va, size, len(data)) != (start, vsize, min(vsize, rawsize)) or data != retail.fill(start, len(data)):
            return False
    return True


def run(objdir, out, hybrid=False, source_data=False, search=(), source_resources=False):
    out.mkdir(parents=True, exist_ok=True)
    retail = None
    linked_diff = {}
    reject = set()   # (VA, size) of source-placed data that did not come out equal to the original's bytes
    native_padding = True
    verified = False
    resource_objects = []
    resource_ranges = []
    pin_data = order_tail = hybrid
    if hybrid:
        retail = hybrid_module.Retail(pindata.retail_path())
        if source_resources:
            obj, resource_ranges = rsrc_pack.build(retail, out)
            resource_objects.append(obj)
        data_obj, _ = hybrid_module.data_object(retail, rsrc=not source_resources)
        (out / "hybrid_data.obj").write_bytes(data_obj)
    bink = out / "binkw32.lib"
    implib.build_from_def(paths.BINKDEF, bink)
    import_archives = import_thunks.long_libraries(paths.LIBDIR, bink, out / "import_libs") if source_data else {}
    directory_pieces, import_targets = idata.plan(retail, import_archives) if source_data else ([], {})
    debug_piece = hybrid_module.split_debug_directory(retail) if source_data else None
    if debug_piece:
        directory_pieces.append(debug_piece)
    library_names = library_symbols([bink])
    extra, rounds = set(), []
    pin_plan = None
    if pin_data:   # derived once from the original; stubgen.plan adds call pins to it
        index = json.loads((objdir / "objects.json").read_text())
        pe, _, pe_sections = pindata.load_retail()
        pin_plan = pindata.derive(objdir, index, equal_rows(objdir, index, load_manifest(), retail), pe, pe_sections)
    for _ in range(MAX_ROUNDS + 4):
        result = stubgen.plan(objdir, library_names, out / "stubs", extra, pin_data=pin_data, pin_plan=pin_plan,
                              order_tail=order_tail, libdir=paths.LIBDIR, retail=retail,
                              source_data=source_data, data_reject=reject, data_search=search,
                              import_archives=import_archives, directory_pieces=directory_pieces)
        objects = result["objects"]
        padding = []
        if source_data:
            data_obj, _ = hybrid_module.data_object(retail, result["_data_pieces"], import_targets=import_targets,
                                                    rsrc=not source_resources, padding=padding if native_padding else None)
            (out / "hybrid_data.obj").write_bytes(data_obj)
        includes = ()
        if hybrid:
            objects = [out / "hybrid_data.obj"] + objects + resource_objects
            includes = result["order_symbols"]
        code, log = link(objects, library_order(bink), out, includes)
        unresolved, duplicates = link_diag.parse_link_log(log)
        rounds.append({"exit": code, "unresolved": len(unresolved), "duplicates": len(duplicates)})
        new = set(unresolved) - extra
        if hybrid and code == 0 and not new:
            image = (out / "image.exe").read_bytes()
            sections = compare_image.image_sections(image)
            verified = sections_match(sections, retail)
            text_padding = [{"va": va, "size": size} for va, size, origin, name in result["text_pieces"]
                            if origin != "retail" and name.startswith("LINK alignment before ")]
            bad_text = datasource.verify_image(image, text_padding, retail) if text_padding else {}
            if bad_text.keys() - reject:
                reject.update(bad_text)
                verified = False
                continue
            if source_data:
                bad = datasource.verify_image(image, result["_data_pieces"], retail)
                bad_padding = datasource.verify_image(image, padding, retail)
                rounds[-1].update(data_pieces_differing=len(bad), alignment_gaps_differing=len(bad_padding))
                if padding and (bad_padding or not verified):
                    # Restore explicit gap sections before rejecting bodies that may merely
                    # have moved. Keep the owning definitions and their relocations intact.
                    native_padding = False
                    verified = False
                    continue
                if bad:
                    reject.update(bad)
                    linked_diff.update({f"0x{va:X}+{size}": [list(d) for d in diffs] for (va, size), diffs in bad.items()})
                    native_padding = True
                    verified = False
                    continue
        if not new:
            break
        extra |= new
    if (out / "image.map").is_file():
        check = mapcheck.check(out / "image.map", out / "stubs/plan.json")
        (out / "mapcheck.json").write_text(json.dumps(check, indent=1) + "\n")
        if hybrid:
            publics, _ = mapcheck.parse_map((out / "image.map").read_text(encoding="latin-1"))
            tail = taillink.check_map(publics, taillink.load_layout())
            (out / "tailcheck.json").write_text(json.dumps(tail, indent=1) + "\n")
            verified &= (check["matched_at_retail_address"] == check["matched_functions"]
                         and check["drift_events"] == 0 and tail["at_retail_address"] == tail["symbols"])
    else:
        verified = False
    if hybrid and verified:
        if debug_piece and debug_piece in result["_data_pieces"]:
            (out / "image.exe").write_bytes(hybrid_module.publish_split_debug(image, retail, debug_piece))
        placement = [[".text", va, size, origin, name] for va, size, origin, name in result["text_pieces"]]
        symbols = []
        for p in result.get("_data_pieces", ()):
            section = ".data" if p["va"] >= retail.by_name[".data"][0] else ".rdata"
            placement.append([section, p["va"], p["size"], p.get("origin", "project"), p["names"][0]])
            owners = p.get("owners") or [p.get("object", "")] * len(p["names"])
            for (name, off, size), owner in zip(data_symbols(p), owners):
                symbols.append([section, p["va"] + off, size, name, p["kind"], owner])
        for pad in padding:
            section = ".data" if pad["va"] >= retail.by_name[".data"][0] else ".rdata"
            placement.append([section, pad["va"], pad["size"], pad["origin"], pad["name"]])
        if source_resources:
            placement.extend(resource_placement(retail, sections, resource_ranges))
        (out / "placement.json").write_text(json.dumps({"pieces": placement, "symbols": symbols}) + "\n")
    elif hybrid:
        (out / "placement.json").unlink(missing_ok=True)  # a previous run cannot vouch for this image
    if linked_diff:
        (out / "data_linked_diff.json").write_text(json.dumps(linked_diff, indent=1) + "\n")
    summary = {k: v for k, v in result.items()
               if k not in ("placed", "objects", "order_symbols", "text_pieces") and not k.startswith("_")}
    summary.update({"rounds": rounds, "link_exit_code": code, "unresolved_after_stubs": len(unresolved),
                    "unresolved_symbols": sorted(unresolved), "duplicates": sorted(duplicates),
                    "warnings": sorted({l.strip() for l in log.splitlines() if "warning LNK" in l})[:200]})
    if hybrid:
        summary["image_verified"] = verified
    return summary


def data_symbols(piece):
    """(name, offset, size) of each symbol in a placed data piece, an alias sharing its address's extent."""
    offsets = piece.get("offsets") or [0] * len(piece["names"])
    starts = sorted(set(offsets))
    ends = dict(zip(starts, starts[1:] + [piece["size"]]))
    return [(name, off, ends[off] - off) for name, off in zip(piece["names"], offsets)]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--objdir", type=Path, default=paths.OBJDIR)
    ap.add_argument("--out", type=Path)
    ap.add_argument("--hybrid", action="store_true", help="runnable image over the original's bytes (see above)")
    ap.add_argument("--source-data", action="store_true", help="with --hybrid: data from the objects where it equals the original's")
    ap.add_argument("--search-literals", action="store_true", help="with --source-data: place unbound literals by content")
    ap.add_argument("--source-resources", action="store_true", help="with --hybrid: compile the Win32 resource script")
    args = ap.parse_args(argv)
    if args.source_resources and not args.hybrid:
        ap.error("--source-resources needs --hybrid")
    if args.source_data and not args.hybrid:
        ap.error("--source-data needs --hybrid")
    if args.search_literals and not args.source_data:
        ap.error("--search-literals needs --source-data")
    if not paths.RETAIL.is_file():
        ap.error("run tools/exelink/prepare.py first")
    out = (args.out or paths.WORK / ("hybrid" if args.hybrid else "stub")).resolve()
    if paths.WORK.resolve() not in out.parents:
        ap.error("the link writes bytes derived from the original: --out must be under build/exelink/")
    summary = run(args.objdir.resolve(), out, hybrid=args.hybrid, source_data=args.source_data,
                  search=("string", "float") if args.search_literals else (), source_resources=args.source_resources)
    (out / "link_report.json").write_text(json.dumps(summary, indent=1) + "\n")
    print(f"LINK exit {summary['link_exit_code']}; unresolved after stubs: {summary['unresolved_after_stubs']}; "
          f"duplicates: {len(summary['duplicates'])}; rounds: {summary['rounds']}")
    print(f"ordered entries {summary['ordered_entries']} (matched {summary['matched_placed']}, "
          f"stubs {summary['stubs_placed']}); demoted to original bytes "
          f"{len(summary['hybrid_rows_demoted_to_retail_bytes'])}")
    if not (out / "image.map").is_file():
        return 1
    mapcheck.print_summary(json.loads((out / "mapcheck.json").read_text()))
    if args.hybrid:
        tail = json.loads((out / "tailcheck.json").read_text())
        print(f"library tail: {tail['at_retail_address']} of {tail['symbols']} symbols at their original addresses "
              f"({tail['displaced']} displaced, {tail['not_in_map']} not in map)")
        if summary["link_exit_code"] == 0:
            compared = compare_image.main([str(out / "image.exe"), "--json", str(out / "compare.json")])
            return compared or int(not summary["image_verified"])
    return 0 if summary["link_exit_code"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
