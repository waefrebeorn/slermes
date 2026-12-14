#!/usr/bin/env python3
"""Oracle for the `command_priority` area: the pure Telegram menu prioritisation.

  commands_telegram_effective_priority  <- hermes_cli/commands_platforms.py:_telegram_command_menu_config
                                           (the priority half: mode-aware, sanitised, first-occurrence-wins)
  commands_prioritize_telegram_menu     <- _prioritize_telegram_menu_candidates (the ordering half)

Fixture: one case per line, {"cfg": <command_menu object or null>, "entries": [[name, desc, key], ...]}.

The seam is `hermes_cli.config.read_raw_config`, which `_telegram_command_menu_config` reads through: the
oracle wraps the case's cfg at platforms.telegram.extra.command_menu and lets the reference do the rest, so the
defaults, the clamp (1..100), the mode fallback to "prepend", the str()/strip filtering of the priority list and
the sanitised dedupe are all the reference's own code.

SCOPE, and it is a real limit rather than a footnote: cmd_entry_t carries no `source`, so the harness builds
CORE candidates only. The reference applies its default priority table to core candidates alone, and resolves a
configured rank against the pre-clamp raw name first -- with short names raw == final, so both sides agree. A
non-core candidate whose name sits in the default table is NOT measured here; the port would rank it and the
reference would not.
"""
import json
import sys
import types

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import hermes_cli.config as HCONF  # noqa: E402
import hermes_cli.commands_platforms as CP  # noqa: E402
import os


def install(cfg):
    """Point read_raw_config at the case's command_menu node (None -> an empty menu)."""
    if cfg is None:
        wrapper = {}
    else:
        wrapper = {"platforms": {"telegram": {"extra": {"command_menu": cfg}}}}
    HCONF.read_raw_config = lambda *a, **k: wrapper


def main() -> int:
    rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH command_priority: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/command_priority.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH command_priority: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH command_priority: harness answered {len(rows)} rows for {len(cases)} cases", file=sys.stderr)

    for i, (got, case) in enumerate(zip(rows, cases)):
        install(case.get("cfg"))
        cands = []
        for e in case.get("entries") or []:
            name = e[0]
            desc = e[1] if len(e) > 1 and e[1] else ""
            key = e[2] if len(e) > 2 and e[2] else name
            cands.append((name, desc, "core", key))
        want_order = [c[0] for c in CP._prioritize_telegram_menu_candidates(cands)]

        # The port's commands_telegram_effective_priority returns a MERGED configured+default list, which has
        # no counterpart in this reference any more (the defaults moved into the tier tables that
        # _prioritize_telegram_menu_candidates consults). So the merged list is checked for the one property it
        # still promises -- no duplicates -- and the ORDER carries the comparison.
        pri = got.get("priority") or []
        if len(pri) != len(set(pri)):
            mism += 1
            print(f"MISMATCH case {i}: merged priority list has duplicates {pri!r}", file=sys.stderr)
        if want_order and got.get("order") != want_order:
            mism += 1
            print(f"MISMATCH case {i} order cfg={case.get('cfg')!r} entries={case.get('entries')!r}", file=sys.stderr)
            print(f"  got : {got.get('order')!r}", file=sys.stderr)
            print(f"  want: {want_order!r}", file=sys.stderr)

    print(f"ORACLE command_priority: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
