#!/usr/bin/env python3
"""emit_shared_metrics_contract.py -- regenerate the shared-metrics contract tables in C from the LIVE contract.

`src/hermes_cli/observability/shared_metrics_drift.c` mirrors the closed tables of
`hermes_cli/observability/shared_metrics_contract.py` (_METRIC_FIELDS, _LEGACY_METRIC_FIELDS,
_COUNTER_DIMENSION_VALUES minus its catalog-backed members, _IDENTIFIER_FIELDS) so the port can answer
`counter_dimensions_shape_is_known` / `conform_counter_dimensions` without a Python runtime. The C block says
"generated, not transcribed" but nothing generated it, so every upstream contract edit left the tables one
revision behind and `w21_sharedmetr_b6c0a5_contract_shape` counted the stale snapshot.

    python tests/emit_shared_metrics_contract.py            # rewrite the generated region
    python tests/emit_shared_metrics_contract.py --check    # exit 1 if it is stale, print what differs

Only the region between the GENERATED markers is touched: the C logic below it is hand-written and stays put.

Two invariants the C side depends on, so they are derived here and never hand-counted:

  * `legacy_sets` is the SUM OF SET SIZES of _LEGACY_METRIC_FIELDS (one metric can carry several drained
    shapes), not the number of metrics -- one row is emitted per (metric, set) pair.
  * Catalog-backed enums (`_CatalogValues`, filled from the installed plugin catalog at run time) are absent
    from ENUM_VALUES and listed in CATALOG_FIELDS instead: the caller supplies that snapshot, exactly as the
    reference does. Emitting them as static values would freeze the installed catalog into the port.

Table order is sorted by (metric[, field]) so the file is stable across Python dict reorderings and a diff shows
only real contract edits. After a rewrite the fixture's recorded shape is stale by construction: bake the area
(harness vs LIVE reference) and re-record only at 0 mismatches. The emitter never touches the fixture.
"""
from __future__ import annotations

import argparse
import importlib
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUARRY = os.path.join(os.path.dirname(REPO), "hermes-agent")
LOCAL_PYBIN = os.path.join(QUARRY, ".venv", "Scripts", "python.exe")
REL_MODULE = "hermes_cli/observability/shared_metrics_contract.py"
DOTTED = "hermes_cli.observability.shared_metrics_contract"
TARGET = os.path.join(REPO, "src", "hermes_cli", "observability", "shared_metrics_drift.c")

BEGIN = "/* --- BEGIN GENERATED: shared-metrics contract tables"
END = "/* --- END GENERATED: shared-metrics contract tables --- */"
LEGACY_BEGIN = "/* --- generated from " + REL_MODULE + " --- */"
CONTRACT_METRICS_HEAD = "static const char *const CONTRACT_METRICS[] = {"

TYPEDEFS = """typedef struct { const char *metric; const char *const *fields; } smd_field_set;
typedef struct { const char *metric; const char *field; const char *const *values; } smd_enum_entry;
typedef struct { const char *metric; const char *field; int max_length; } smd_ident_entry;
typedef struct { const char *metric; const char *field; } smd_field_pair;"""

# The catalog seam, stated where the table it shapes is emitted.
CATALOG_NOTE = """/* Closed enum sets. Catalog-backed fields are absent here on purpose: they
 * travel in the caller's catalog snapshot. */"""


def load_live():
    """Import the contract module out of the quarry IN THIS PROCESS.

    The module imports as part of its package (relative imports) and that package pulls the quarry's third-party
    dependencies (agent.error_classifier -> utils.files -> ruamel), so a bare system interpreter cannot load it.
    When this script was started by such an interpreter, re-run IT under the quarry venv and relay the child's
    output -- the canonical interpreter for this repo's oracles is the same one (PYPYTHON in bake_all_oracles).
    """
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    try:
        return importlib.import_module(DOTTED)
    except Exception:
        if (os.environ.get("SMC_EMIT_REEXEC") != "1" and os.path.isfile(LOCAL_PYBIN)
                and os.path.abspath(sys.executable).lower() != os.path.abspath(LOCAL_PYBIN).lower()):
            os.environ["SMC_EMIT_REEXEC"] = "1"
            proc = subprocess.run([LOCAL_PYBIN, os.path.abspath(__file__)] + sys.argv[1:],
                                  capture_output=True, text=True)
            sys.stdout.write(proc.stdout)
            sys.stderr.write(proc.stderr)
            raise SystemExit(proc.returncode)
        raise


def c_string(s: str) -> str:
    out = []
    for ch in s:
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\t":
            out.append("\\t")
        elif ord(ch) < 32:
            out.append("\\x%02x" % ord(ch))
        else:
            out.append(ch)
    return '"' + "".join(out) + '"'


def row_array(name: str, values) -> str:
    body = ", ".join([c_string(v) for v in values] + ["NULL"])
    return "static const char *const %s[] = {%s};" % (name, body)


def shape_of(mod) -> dict:
    catalog_flag = mod._CatalogValues
    values = mod._COUNTER_DIMENSION_VALUES
    static = [(m, f, allowed) for m, fields in values.items() for f, allowed in fields.items()
              if not isinstance(allowed, catalog_flag)]
    catalog = [(m, f) for m, fields in values.items() for f, allowed in fields.items()
               if isinstance(allowed, catalog_flag)]
    return {
        "metrics": len(mod._METRIC_FIELDS),
        "metric_field_slots": sum(len(v) for v in mod._METRIC_FIELDS.values()),
        "legacy_sets": sum(len(sets) for sets in mod._LEGACY_METRIC_FIELDS.values()),
        "static_enum_fields": len(static),
        "catalog_fields": len(catalog),
        "ident_fields": sum(len(fields) for fields in mod._IDENTIFIER_FIELDS.values()),
        "enum_values": sum(len(allowed) for _m, _f, allowed in static),
    }


def build_region(mod) -> str:
    catalog_flag = mod._CatalogValues
    metric_fields = sorted((m, sorted(fields)) for m, fields in mod._METRIC_FIELDS.items())
    static_enums = sorted((m, f, sorted(allowed))
                          for m, fields in mod._COUNTER_DIMENSION_VALUES.items()
                          for f, allowed in fields.items() if not isinstance(allowed, catalog_flag))
    catalog_fields = sorted((m, f) for m, fields in mod._COUNTER_DIMENSION_VALUES.items()
                            for f, allowed in fields.items() if isinstance(allowed, catalog_flag))
    ident_fields = sorted((m, f, int(limit)) for m, fields in mod._IDENTIFIER_FIELDS.items()
                          for f, limit in fields.items())
    legacy_sets = [(m, sorted(s)) for m, sets in sorted(mod._LEGACY_METRIC_FIELDS.items()) for s in sets]

    lines = [BEGIN + " (tests/emit_shared_metrics_contract.py) --- */", TYPEDEFS, ""]

    lines.append("/* metric -> closed dimension field set (fields + identifier fields) */")
    for i, (_m, fields) in enumerate(metric_fields):
        lines.append(row_array("SMD_MF_%d" % i, fields))
    lines.append("")
    lines.append("static const smd_field_set METRIC_FIELDS[] = {")
    for i, (metric, _fields) in enumerate(metric_fields):
        lines.append("    {%s, SMD_MF_%d}," % (c_string(metric), i))
    lines += ["    {NULL, NULL}", "};", ""]

    lines.append("/* Older field sets still accepted at packaging, one row per drained shape. */")
    for i, (_m, fields) in enumerate(legacy_sets):
        lines.append(row_array("SMD_LG_%d" % i, fields))
    lines.append("")
    lines.append("static const smd_field_set LEGACY_SETS[] = {")
    for i, (metric, _fields) in enumerate(legacy_sets):
        lines.append("    {%s, SMD_LG_%d}," % (c_string(metric), i))
    lines += ["    {NULL, NULL}", "};", ""]

    lines += CATALOG_NOTE.splitlines()
    for i, (_m, _f, values) in enumerate(static_enums):
        lines.append(row_array("SMD_EN_%d" % i, values))
    lines.append("")
    lines.append("static const smd_enum_entry ENUM_VALUES[] = {")
    for i, (metric, field, _values) in enumerate(static_enums):
        lines.append("    {%s, %s, SMD_EN_%d}," % (c_string(metric), c_string(field), i))
    lines += ["    {NULL, NULL, NULL}", "};", ""]

    lines.append("static const smd_field_pair CATALOG_FIELDS[] = {")
    for metric, field in catalog_fields:
        lines.append("    {%s, %s}," % (c_string(metric), c_string(field)))
    lines += ["    {NULL, NULL}", "};", ""]

    lines.append("static const smd_ident_entry IDENT_FIELDS[] = {")
    for metric, field, limit in ident_fields:
        lines.append("    {%s, %s, %d}," % (c_string(metric), c_string(field), limit))
    lines += ["    {NULL, NULL, 0}", "};", ""]

    lines.append(CONTRACT_METRICS_HEAD)
    for metric, _fields in metric_fields:
        lines.append("    %s," % c_string(metric))
    lines += ["    NULL", "};", END]
    return "\n".join(lines) + "\n"


def find_region(lines: list[str]) -> tuple[int, int]:
    """Locate the generated region: explicit markers, else the legacy header + CONTRACT_METRICS tail."""
    start = end = None
    for i, line in enumerate(lines):
        if line.startswith(BEGIN) or line.strip() == LEGACY_BEGIN:
            start = i
            break
    if start is None:
        raise SystemExit("cannot find the generated region in %s (no marker, no legacy header)" % TARGET)
    for i in range(start, len(lines)):
        if lines[i].startswith(END):
            end = i
            break
    if end is None:
        for i in range(start, len(lines)):
            if lines[i].startswith(CONTRACT_METRICS_HEAD):
                for j in range(i + 1, len(lines)):
                    if lines[j].strip() == "};":
                        end = j
                        break
                break
    if end is None:
        raise SystemExit("cannot find the end of the generated region in %s" % TARGET)
    return start, end


def splice(text: str, region: str) -> str:
    lines = text.split("\n")
    start, end = find_region(lines)
    return "\n".join(lines[:start]) + "\n" + region + "\n".join(lines[end + 1:])


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    try:
        mod = load_live()
    except Exception as exc:  # a broken reference must be loud, but not a stack trace in the middle of a bake
        print("cannot load the live contract: %s: %s" % (type(exc).__name__, exc), file=sys.stderr)
        return 2
    region = build_region(mod)
    shape = shape_of(mod)
    summary = ", ".join("%s=%d" % (k, v) for k, v in shape.items())
    with open(TARGET, encoding="utf-8") as fh:
        current = fh.read()
    text = splice(current, region)
    if args.check:
        if current != text:
            print("STALE: src/hermes_cli/observability/shared_metrics_drift.c differs from the live contract (%s)"
                  % summary)
            return 1
        print("OK: shared_metrics_drift.c tables match the live contract (%s)" % summary)
        return 0
    with open(TARGET, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)
    print("wrote src/hermes_cli/observability/shared_metrics_drift.c (%s)" % summary)
    return 0


if __name__ == "__main__":
    sys.exit(main())
