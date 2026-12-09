"""twin for agent/verification_evidence.py:_prune_old_events."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_prune_old_events"
    C_FN = "_prune_old_events"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin seeded one fixed
            # fresh row for every input. Seed crafted rows from
            # the fixture (explicit events/state, or a generated
            # run), prune, and render
            # count|first-status|last-status|state-exists|total
            # for the target (session,root).
            conn = sqlite3.connect(":memory:")
            self._mod._ensure_schema(conn)
            keys = fx.get("keys") or []
            gen = fx.get("gen")
            if gen:
                evs = []
                for i in range(int(gen.get("n") or 0)):
                    st = gen.get("last_status") if i == int(gen.get("n") or 0) - 1 else gen.get("status")
                    evs.append({"at": "2026-12-08T00:00:00.%06d+00:00" % i, "status": st or "passed"})
                keys = [{"sid": gen.get("sid") or "s", "root": gen.get("root") or "r",
                         "events": evs, "state": gen.get("state")}] + list(keys)
            ids = {}
            for k in keys:
                sid = k.get("sid") or "s"
                root = k.get("root") or "r"
                idlist = []
                for e in k.get("events") or []:
                    cur = conn.execute(
                        "INSERT INTO verification_events(created_at, session_id, cwd, root, command, canonical_command, kind, scope, status, exit_code, output_summary)"
                        " VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                        (e.get("at") or "", sid, ".", root, "pytest", "pytest", "test", "full",
                         e.get("status") or "passed", 0, ""))
                    idlist.append(cur.lastrowid)
                ids[(sid, root)] = idlist
                st = k.get("state")
                if st is not None:
                    last = st.get("last")
                    leid = idlist[last] if (isinstance(last, int) and 0 <= last < len(idlist)) else None
                    conn.execute(
                        "INSERT INTO verification_state(session_id, root, last_event_id, last_edit_at, changed_paths_json)"
                        " VALUES (?, ?, ?, ?, '[]')",
                        (sid, root, leid, st.get("edited_at")))
            conn.commit()
            tgt = fx.get("target") or {}
            tsid = tgt.get("sid") or "s"
            troot = tgt.get("root") or "r"
            self._fn(conn, session_id=tsid, root=troot)
            rows = conn.execute(
                "SELECT status FROM verification_events WHERE session_id = ? AND root = ? ORDER BY id",
                (tsid, troot)).fetchall()
            first = rows[0][0] if rows else ""
            last = rows[-1][0] if rows else ""
            state = conn.execute(
                "SELECT COUNT(*) FROM verification_state WHERE session_id = ? AND root = ?",
                (tsid, troot)).fetchone()[0]
            total = conn.execute("SELECT COUNT(*) FROM verification_events").fetchone()[0]
            return "%d|%s|%s|%d|%d" % (len(rows), first, last, 1 if state else 0, total)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
