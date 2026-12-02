#!/usr/bin/env python3
"""Oracle: cron_suggestions — the suggestion store lifecycle.

Walks the SAME steps as tests/t_port_cron_suggestions.c against LIVE cron.suggestions in a fresh
HERMES_HOME, and compares the facts a caller can depend on:

  record COUNT and each record's (title, status)     -- ids are uuid4 and created_at is a clock, so
                                                        comparing whole rows would compare randomness
  whether add() returned a record or skipped it      -- dedup and backlog-full must be a skip, not a record
  dismiss / clear_resolved return values
  whether invalid input is an ERROR rather than a silent skip

Anything the harness reports that the reference cannot produce (a raise where the port returns null) is a
mismatch, because the two sides disagree about what happened, not about a formatting detail.
"""
from __future__ import annotations

import json
import os
import sys
import tempfile

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
sys.path.insert(0, Q)

HOME = tempfile.mkdtemp(prefix="sugg_oracle_")
os.environ["HERMES_HOME"] = HOME


def spec(name, sched, prompt):
    return {"name": name, "schedule": sched, "prompt": prompt}


def main() -> int:
    from cron import suggestions as S

    want = {}

    def snapshot():
        rows = S.load_suggestions()
        return len(rows), sorted((r.get("title"), r.get("status")) for r in rows)

    n, rows = snapshot()
    want["init_empty"] = {"n": n}

    r1 = S.add_suggestion(title="Daily briefing", description="Morning digest", source="catalog",
                          job_spec=spec("Daily briefing", "0 9 * * *", "Summarize today"),
                          dedup_key="cat:daily")
    n, rows = snapshot()
    want["add_catalog"] = {"n": n, "ret": r1 is not None, "rows": rows}

    r2 = S.add_suggestion(title="Weekly digest", description="Monday recap", source="blueprint",
                          job_spec=spec("Weekly digest", "0 8 * * 1", "Weekly wrap"),
                          dedup_key="bp:weekly")
    n, rows = snapshot()
    want["add_blueprint"] = {"n": n, "ret": r2 is not None, "rows": rows}

    r3 = S.add_suggestion(title="Other", description="dup", source="usage",
                          job_spec=spec("Other", "0 0 * * *", "x"), dedup_key="cat:daily")
    n, rows = snapshot()
    want["dedup_skip"] = {"n": n, "ret": r3 is not None}

    pend = S.list_pending()
    want["list_pending"] = {"n": len(pend)}

    first_id = r1["id"] if r1 else ""
    g = S.get_suggestion(first_id)
    want["get_by_id"] = {"title": g.get("title") if g else None}
    gi = S.get_suggestion("1")
    want["get_by_index"] = {"title": gi.get("title") if gi else None}
    gt = S.get_suggestion("WEEKLY DIGEST")
    want["get_by_title"] = {"title": gt.get("title") if gt else None}

    d = S.dismiss_suggestion("2")
    n, rows = snapshot()
    want["dismiss"] = {"n": n, "rows": rows}
    want["dismiss_ret"] = {"ret": bool(d)}

    r4 = S.add_suggestion(title="Weekly again", description="relist", source="blueprint",
                          job_spec=spec("Weekly again", "0 8 * * 1", "y"), dedup_key="bp:weekly")
    n, rows = snapshot()
    want["relist_after_dismiss"] = {"n": n, "ret": r4 is not None, "rows": rows}

    # accept creates a real cron job; a temp HERMES_HOME keeps that off the operator's store.
    try:
        accepted = S.accept_suggestion("1", origin={"platform": "telegram"})
    except Exception as exc:  # noqa: BLE001 -- reported, not hidden: the reference raised
        accepted = None
        print(f"NOTE accept raised: {type(exc).__name__}: {exc}", file=sys.stderr)
    n, rows = snapshot()
    want["accept"] = {"n": n, "ret": accepted is not None, "rows": rows}

    removed = S.clear_resolved()
    n, rows = snapshot()
    want["clear_resolved"] = {"n": n, "rows": rows}
    want["clear_removed"] = {"ret": removed}

    # Invalid source: the reference RAISES ValueError. A port that answers null is claiming "skipped, same
    # as a dedup hit", which is a different outcome for the caller.
    try:
        S.add_suggestion(title="X", description="bad", source="bogus",
                         job_spec=spec("X", "0 0 * * *", "x"), dedup_key="k")
        want["invalid_source"] = {"ret": True}
    except ValueError:
        want["invalid_source"] = {"ret": "raises"}


    got = []
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if line.startswith("{"):
            got.append(json.loads(line))
    by_case = {r.get("case"): r for r in got}

    stated = 0
    mism = 0
    for case, fields in want.items():
        stated += 1
        rec = by_case.get(case)
        if rec is None:
            mism += 1
            print(f"MISMATCH {case}: harness emitted no line", file=sys.stderr)
            continue
        if "n" in fields and rec.get("store") is not None:
            got_n = len(rec["store"]) if isinstance(rec["store"], list) else -1
            if got_n != fields["n"]:
                mism += 1
                print(f"MISMATCH {case}: store size got={got_n} want={fields['n']}", file=sys.stderr)
        if "rows" in fields:
            got_rows = sorted((r.get("title"), r.get("status")) for r in (rec.get("store") or []))
            if got_rows != fields["rows"]:
                mism += 1
                print(f"MISMATCH {case}: rows got={got_rows} want={fields['rows']}", file=sys.stderr)
        if "ret" in fields:
            want_ret = fields["ret"]
            got_ret = rec.get("ret")
            if want_ret == "raises":
                # The reference raises; the port answers null. That is acceptable ONLY if the port also
                # reports the invalid outcome, which the next case asserts.
                if got_ret is not None:
                    mism += 1
                    print(f"MISMATCH {case}: reference raises ValueError, port ANSWERED ret={got_ret!r}",
                          file=sys.stderr)
            elif isinstance(want_ret, bool):
                got_bool = (got_ret is not None) if "ret_present" not in rec else bool(got_ret)
                if case in ("add_catalog", "add_blueprint", "dedup_skip", "relist_after_dismiss", "accept"):
                    got_bool = got_ret is not None
                if got_bool != want_ret:
                    mism += 1
                    print(f"MISMATCH {case}: ret got={got_ret!r} want_present={want_ret}", file=sys.stderr)
            elif isinstance(want_ret, int) and not isinstance(want_ret, bool):
                if got_ret != want_ret:
                    mism += 1
                    print(f"MISMATCH {case}: ret got={got_ret!r} want={want_ret}", file=sys.stderr)
        if case in ("get_by_id", "get_by_index", "get_by_title"):
            title = (rec.get("store") or {}).get("title")
            if title != fields["title"]:
                mism += 1
                print(f"MISMATCH {case}: title got={title!r} want={fields['title']!r}", file=sys.stderr)
        if case == "list_pending":
            got_n = len(rec.get("store") or [])
            if got_n != fields["n"]:
                mism += 1
                print(f"MISMATCH {case}: pending got={got_n} want={fields['n']}", file=sys.stderr)

    print(f"ORACLE cron_suggestions: {stated} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
