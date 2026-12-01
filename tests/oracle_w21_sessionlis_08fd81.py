#!/usr/bin/env python3
"""Differential oracle for persistence/sqlite/conversation/_store/session_list.py
(gate w21_sessionlis_08fd81).

The live module is imported as-is; the three DB reads it makes are seams and are
replaced per case with the fixture's `chains` / `tip_rows` / `title_rows` maps --
the same values the Python function holds after its batched queries:

    live.get_compression_chain(db, sid)          -> chains.get(sid, [])
    live._get_session_rich_rows_batch(db, ids, compact_rows=...) -> subset(tip_rows)
    db._read_all("SELECT id, title ... WHERE title IS NOT NULL ...", chunk) -> subset(title_rows)

`project_compression_tips` itself (which roots rotate, the field override set,
the title carry-back from the nearest titled segment, `_lineage_*`,
`continuation_kind`) is executed live.
"""
import importlib
import json
import sys
from pathlib import Path

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

REPO = Path(__file__).resolve().parent.parent
QUARRY = REPO.parent / "hermes-agent"
GATE = "w21_sessionlis_08fd81"

if str(QUARRY) not in sys.path:
    sys.path.insert(0, str(QUARRY))

live = importlib.import_module("persistence.sqlite.conversation._store.session_list")


class TitlesDB:
    """The `db` seam.

    `title_rows` is the result of the live SQL `SELECT id, title FROM sessions
    WHERE title IS NOT NULL AND id IN (...)`, keyed by id. The real `_read_all`
    returns no row for an id the table does not hold and none for a NULL title,
    which is exactly the subset returned here.
    """

    def __init__(self, title_rows):
        self.title_rows = title_rows if isinstance(title_rows, dict) else {}

    def _read_all(self, _sql, chunk):
        return {i: self.title_rows[i] for i in chunk if self.title_rows.get(i) is not None}


def expected(r):
    chains = r.get("chains")
    tip_rows = r.get("tip_rows")
    chains = chains if isinstance(chains, dict) else {}
    tip_rows = tip_rows if isinstance(tip_rows, dict) else {}
    db = TitlesDB(r.get("title_rows"))
    live.get_compression_chain = lambda _db, sid: chains.get(sid, [])
    live._get_session_rich_rows_batch = (
        lambda _db, ids, compact_rows=False: {k: v for k, v in tip_rows.items() if k in ids}
    )
    try:
        return live.project_compression_tips(db, r.get("sessions"), bool(r.get("compact_rows", False)))
    except Exception as exc:  # noqa: BLE001 - reported as the harness shapes it
        return {"status": "error", "type": type(exc).__name__, "message": str(exc)}


def main():
    cases = mism = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            r = json.loads(line)
        except ValueError:
            continue
        if not isinstance(r, dict) or r.get("func") not in ("project", "tips"):
            continue
        cases += 1
        py = expected(r)
        got = r.get("out")
        if py != got:
            mism += 1
            print("MISMATCH case=%r\n  py=%r\n   c=%r" % (r.get("case"), py, got), file=sys.stderr)
    print("ORACLE %s: %d cases, %d mismatches" % (GATE, cases, mism))
    sys.exit(1 if mism else 0)


if __name__ == "__main__":
    main()
