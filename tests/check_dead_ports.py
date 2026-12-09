#!/usr/bin/env python3
"""Devil's-advocate gate: find PoP-credited ports that cannot execute.

A PoP annotation is a claim. If the C function it names is `static` and the
translation unit exports no other entry point, the object contributes nothing
to the binary: the linker drops it. Wiring such an object into objects.mk
raises the scanner count without moving runtime behavior one byte.

This script does source-level triage (fast, no build) and can be tightened
with nm later. Report mode exits 0; --fail-on-wired-dead exits 1 when a
wired object is dead, so it can become a CI gate (DA-5 built-link criterion).
"""
import argparse
import json
import re
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
POP = re.compile(r'/\*\s*PoP:\s*([A-Za-z_]\w*)\s*@\s*([^\s:]+):([^\s*]+)\s*\*/')
DEFN = r'^[A-Za-z_][\w\s\*]*?\b{name}\s*\([^;]*?\)\s*\{{'


def is_static(src: str, name: str) -> bool | None:
    """Locate a definition and report whether it is static. None = not found."""
    m = re.search(DEFN.format(name=re.escape(name)), src, re.M)
    if not m:
        return None
    line_start = src.rfind('\n', 0, m.start()) + 1
    head = src[line_start:m.start()]
    return bool(re.search(r'\bstatic\b', head)) or bool(re.search(r'\bstatic\b', m.group(0).split(name)[0]))


def has_external_entry(src: str) -> bool:
    """Any non-static top-level function definition in the file."""
    for m in re.finditer(r'^([A-Za-z_][\w\s*]*?)\b([A-Za-z_]\w*)\s*\([^;]*?\)\s*\{', src, re.M):
        decl = m.group(1)
        if 'static' not in decl and 'typedef' not in decl:
            return True
    return False


def has_internal_call(src: str, names: set[str]) -> bool:
    """True if any function defined in the file is called by another definition in it.

    A self-contained helper (all-static, no external entry) that calls its own
    functions is NOT dead: the linker keeps the object and the called statics
    execute. Only a wired object whose functions are never called contributes
    nothing, so internal callers disqualify the dead label (DA-5).
    """
    for n in names:
        if len(re.findall(r'\b' + re.escape(n) + r'\s*\(', src)) > 1:
            return True
    return False


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('--fail-on-wired-dead', action='store_true')
    ap.add_argument('--json-out', default=None)
    ap.add_argument('--baseline', default=None,
                    help='JSON baseline of known-dead files; only NEW dead objects fail the gate')
    args = ap.parse_args()

    objects = set()
    obj_mk = ROOT / 'build' / 'objects.mk'
    if obj_mk.exists():
        objects = set(re.findall(r'[\w./\\-]+\.o', obj_mk.read_text(encoding='utf-8', errors='replace')))

    files, dead, wired_dead, unresolved = 0, [], [], []
    for src in list((ROOT / 'src').rglob('*.c')) + list((ROOT / 'lib').rglob('*.c')):
        text = src.read_text(encoding='utf-8', errors='replace')
        claims = POP.findall(text)
        if not claims:
            continue
        files += 1
        rel = src.relative_to(ROOT).as_posix()
        names = set(m.group(1) for m in re.finditer(
            r'^[A-Za-z_][\w\s*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{', text, re.M))
        flags = [is_static(text, name) for name, _, _ in claims]
        missing = sum(f is None for f in flags)
        static_only = bool(flags) and all(f is True for f in flags)
        if missing:
            unresolved.append((rel, missing, len(flags)))
        if static_only and not has_external_entry(text) and not has_internal_call(text, names):
            obj = rel[:-2] + '.o'
            rec = {'file': rel, 'claims': len(flags), 'wired': obj in objects}
            dead.append(rec)
            if obj in objects:
                wired_dead.append(rec)

    known = set()
    if args.baseline:
        base = json.loads(Path(args.baseline).read_text(encoding='utf-8'))
        rows = base['dead'] if isinstance(base, dict) else base
        known = {r['file'] if isinstance(r, dict) else r for r in rows}
    new_dead = [r for r in dead if r['file'] not in known]
    new_wired = [r for r in wired_dead if r['file'] not in known]

    dead.sort(key=lambda r: (-r['claims'], r['file']))
    print(f'PoP-tagged C files: {files}')
    print(f'dead (all PoP fns static, no external entry, no internal calls): {len(dead)}')
    print(f'  of those wired into objects.mk: {len(wired_dead)}')
    if args.baseline:
        print(f'baseline: {len(known)} known-dead; NEW dead: {len(new_dead)}, '
              f'NEW wired-dead: {len(new_wired)}')
        for r in new_wired[:20]:
            print(f"  NEW WIRED DEAD: {r['file']} ({r['claims']} claims)")
    print(f'claims with unresolved definitions: {sum(n for _, n, _ in unresolved)} '
          f'in {len(unresolved)} files')
    print('\nTop dead files by claim count:')
    for r in dead[:25]:
        print(f"  {r['claims']:3d} {'WIRED' if r['wired'] else '     '}  {r['file']}")
    by_dir = Counter(r['file'].split('/')[1] if '/' in r['file'] else r['file'] for r in dead)
    print('\nBy directory:', dict(by_dir.most_common(12)))

    if args.json_out:
        Path(args.json_out).write_text(json.dumps({
            'pop_files': files, 'dead': dead, 'wired_dead': wired_dead,
            'unresolved': unresolved}, indent=2), encoding='utf-8')
    blocking = new_wired if args.baseline else wired_dead
    return 1 if (args.fail_on_wired_dead and blocking) else 0


if __name__ == '__main__':
    raise SystemExit(main())
