"""Audit PoP comments against the live reference: does the cited Python symbol still exist?

Every ported function carries a comment like

    /* PoP: file_safety_get_safe_write_roots @ agent/file_safety.py:get_safe_write_roots */

That comment is the only thing tying C code to a reference function, and the scanner trusts it. When
upstream deletes or renames the function, the comment survives and the area keeps measuring a phantom --
gateway_short_label is exactly that: hermes_cli/setup.py no longer contains _gateway_platform_short_label,
but the port ships an implementation and a harness for it.

This reports three classes, never a pass/fail:
  MODULE_GONE  the cited .py file does not exist in the reference
  SYMBOL_GONE  the file exists but defines no def/class/assignment with that name
  OK           the symbol is defined (name appears as a definition)

Usage: python tests/audit_phantom_pop.py [--limit N] [--json PATH]
"""
import argparse
import json
import re
import sys
from pathlib import Path

REF = Path(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
SRC = Path("src")

POP = re.compile(r"PoP:\s*([A-Za-z0-9_]+)\s*@\s*([A-Za-z0-9_./]+\.py)\s*:\s*([A-Za-z0-9_]+)")
_INDEX: dict[str, list[Path]] = {}


def resolve(module: str, c_file: Path) -> Path | None:
    """Find the cited .py in the reference.

    PoP comments cite either a full repo-relative path (agent/file_safety.py) or a BARE filename
    (adapter.py), which is what most of the platform wrappers do. A bare name resolves against the
    reference directory mirroring the C file's own location (src/plugins/platforms/telegram/adapter.c ->
    plugins/platforms/telegram/adapter.py), so the citation is read in the context it was written.
    """
    direct = REF / module
    if direct.exists():
        return direct
    if "/" in module:
        return None
    if not _INDEX:
        # os.walk with pruning, not rglob: the reference carries a .venv and node_modules, and an unpruned
        # rglob over them takes over ten minutes and finds nothing but third-party modules.
        import os

        skip = {".git", ".venv", "venv", "node_modules", "__pycache__", "site-packages", ".tox", "dist", "build"}
        for root, dirs, files in os.walk(REF):
            dirs[:] = [d for d in dirs if d not in skip]
            for f in files:
                if f.endswith(".py"):
                    full = Path(root) / f
                    _INDEX.setdefault(f, []).append(full)
    cands = _INDEX.get(module, [])
    if not cands:
        return None
    mirror = c_file.relative_to(SRC).with_suffix("").parent
    best = [c for c in cands if c.parent.as_posix().endswith(mirror.as_posix())]
    return best[0] if best else None


def defined(text: str, name: str) -> bool:
    """True when the reference defines the name -- anchored, so a mention in a call or a docstring does not
    count as a definition."""
    pats = (
        rf"(^|\s)def {re.escape(name)}\(",
        rf"(^|\s)class {re.escape(name)}[(:]",
        rf"^{re.escape(name)}\s*=",
        rf"^{re.escape(name)}\s*:",
    )
    for p in pats:
        if re.search(p, text, re.MULTILINE):
            return True
    # A citation may name a method: Class._method. The definition is just `def _method(`.
    if "." in name:
        leaf = name.rsplit(".", 1)[1]
        if re.search(rf"(^|\s)def {re.escape(leaf)}\(", text, re.MULTILINE):
            return True
    return False


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--json", dest="json_path", default="")
    ap.add_argument("--show", type=int, default=15, help="how many examples per class to print")
    args = ap.parse_args()

    files = sorted(SRC.rglob("*.c"))
    if args.limit:
        files = files[: args.limit]

    rows = []
    for cfile in files:
        try:
            text = cfile.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        for m in POP.finditer(text):
            c_sym, mod, fn = m.groups()
            target = resolve(mod, cfile)
            if target is None:
                status = "MODULE_GONE"
            else:
                try:
                    body = target.read_text(encoding="utf-8", errors="replace")
                except OSError:
                    status = "MODULE_GONE"
                else:
                    status = "OK" if defined(body, fn) else "SYMBOL_GONE"
            rows.append({"c_file": str(cfile), "c_symbol": c_sym, "module": mod,
                         "python_symbol": fn, "status": status})

    counts = {}
    for r in rows:
        counts[r["status"]] = counts.get(r["status"], 0) + 1

    print(f"PoP comments scanned: {len(rows)}")
    for k in ("OK", "SYMBOL_GONE", "MODULE_GONE"):
        print(f"  {k:<12} {counts.get(k, 0)}")

    for status in ("SYMBOL_GONE", "MODULE_GONE"):
        bad = [r for r in rows if r["status"] == status]
        if not bad:
            continue
        print(f"\n{status} (first {min(args.show, len(bad))} of {len(bad)}):")
        for r in bad[: args.show]:
            print(f"  {r['c_file']}: {r['c_symbol']} -> {r['module']}:{r['python_symbol']}")

    if args.json_path:
        Path(args.json_path).write_text(json.dumps(rows, indent=1), encoding="utf-8")
        print(f"\nfull list: {args.json_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
