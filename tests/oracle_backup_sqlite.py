#!/usr/bin/env python3
"""Oracle: backup_sqlite — the emergency state.db preflight.

Grades src/hermes_cli/port_backup_sqlite.c (bsq_uses_wal, bsq_preflight_state_db,
bsq_reclaim_abandoned_staging) against hermes_cli/backup_sqlite.py by building the same SQLite fixtures in
this process and asking the reference functions the same questions the harness asks.

Compared per case: whether a path was produced, how many .bak files survive (the reference prunes to two),
whether every surviving snapshot passes quick_check, and how many abandoned .partial files survive the
sweep. Timestamps and exact paths are not compared -- the two processes build their own fixtures, so a path
diff would measure the temp dir rather than the preflight.
"""
from __future__ import annotations

import os
import sqlite3
import sys
import tempfile
import time
from pathlib import Path

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
sys.path.insert(0, Q)

PREFIX = "state.db.pre-update-emergency-"


def make_db(path: Path, wal: bool) -> None:
    conn = sqlite3.connect(str(path))
    try:
        conn.execute("CREATE TABLE IF NOT EXISTS sessions(id INTEGER PRIMARY KEY, body TEXT)")
        conn.execute("PRAGMA journal_mode=" + ("WAL" if wal else "DELETE"))
        conn.execute("BEGIN")
        for i in range(200):
            conn.execute("INSERT INTO sessions(body) VALUES (?)", (f"row {i} with some filler text",))
        conn.execute("COMMIT")
    finally:
        conn.close()


def quick_check(path: Path) -> bool:
    try:
        conn = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    except Exception:  # noqa: BLE001
        return False
    try:
        return conn.execute("PRAGMA quick_check").fetchall() == [("ok",)]
    except Exception:  # noqa: BLE001
        return False
    finally:
        conn.close()


def baks(home: Path) -> list:
    return sorted(home.glob("*.bak"))


def main() -> int:
    from hermes_cli import backup_sqlite as bsq

    root = Path(tempfile.mkdtemp(prefix="bsq_oracle_"))
    want = {}

    jdir = root / "journal"
    jdir.mkdir()
    make_db(jdir / "state.db", wal=False)
    want["uses_wal:journal"] = {"ret": 1 if bsq._uses_wal(jdir / "state.db") else 0}
    for label in ("journal_first", "journal_second", "journal_third"):
        r = bsq.preflight_state_db(jdir)
        want[f"preflight:{label}"] = {
            "path_set": 1 if isinstance(r.get("path"), str) else 0,
            "baks": len(baks(jdir)),
            "baks_ok": 1 if (baks(jdir) and all(quick_check(p) for p in baks(jdir))) else 0,
        }
    want["prune:journal_after_three"] = {"baks": len(baks(jdir))}

    wdir = root / "wal"
    wdir.mkdir()
    make_db(wdir / "state.db", wal=True)
    want["uses_wal:wal"] = {"ret": 1 if bsq._uses_wal(wdir / "state.db") else 0}
    r = bsq.preflight_state_db(wdir)
    want["preflight:wal_first"] = {
        "path_set": 1 if isinstance(r.get("path"), str) else 0,
        "baks": len(baks(wdir)),
        "baks_ok": 1 if (baks(wdir) and all(quick_check(p) for p in baks(wdir))) else 0,
    }

    edir = root / "empty"
    edir.mkdir()
    r = bsq.preflight_state_db(edir)
    want["preflight:missing_db"] = {
        "path_set": 1 if isinstance(r.get("path"), str) else 0,
        "baks": len(baks(edir)),
        "baks_ok": 1 if (baks(edir) and all(quick_check(p) for p in baks(edir))) else 0,
    }

    sdir = root / "sweep"
    sdir.mkdir()
    old = sdir / f"{PREFIX}old-1.partial"
    new = sdir / f"{PREFIX}new-2.partial"
    old.write_text("x")
    new.write_text("x")
    three_hours_ago = time.time() - 3 * 3600
    os.utime(old, (three_hours_ago, three_hours_ago))
    bsq._reclaim_abandoned_staging(sdir, PREFIX)
    want["sweep:old_and_fresh"] = {"partials": len(list(sdir.glob("*.partial")))}

    import json
    got = []
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if line.startswith("{"):
            got.append(json.loads(line))

    cases = mism = 0
    for rec in got:
        family, case = rec.get("family"), rec.get("case")
        key = f"{family}:{case}"
        if key not in want:
            continue
        cases += 1
        expected = want[key]
        for field, value in expected.items():
            if rec.get(field) != value:
                mism += 1
                print(f"MISMATCH {key}.{field}: got={rec.get(field)!r} want={value!r}", file=sys.stderr)
    missing = [k for k in want if f"{k.split(':', 1)[0]}:{k.split(':', 1)[1]}" not in
               {f"{r.get('family')}:{r.get('case')}" for r in got}]
    for k in missing:
        mism += 1
        print(f"MISMATCH {k}: harness emitted no line", file=sys.stderr)

    print(f"ORACLE backup_sqlite: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
