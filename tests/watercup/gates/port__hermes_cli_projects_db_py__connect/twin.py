"""twin for hermes_cli/projects_db.py:connect (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "connect"
    C_FN = "pdb_connect"

    def call(self, inp, inputs, idx=0):
        # connect() returns a live Connection (unstable render --
        # the old GATE DEFECT). Project to rc|tables|projects-cols
        # like the harness. Kinds: fresh / legacy (minimal
        # pre-created projects table -> migration arm).
        import json as _json
        import sqlite3 as _sq
        import tempfile
        from pathlib import Path as _P
        fx = _json.loads(inp)
        kind = fx.get("kind") or "fresh"
        d = _P(tempfile.mkdtemp(prefix="wc_pdb_"))
        p = d / "projects.db"
        if kind == "legacy":
            c = _sq.connect(str(p))
            c.execute(
                "CREATE TABLE projects (id TEXT PRIMARY KEY, slug TEXT NOT NULL UNIQUE,"
                " name TEXT NOT NULL, created_at INTEGER NOT NULL)")
            c.commit()
            c.close()
        conn = self._fn(p)
        try:
            tables = sorted(r[0] for r in conn.execute(
                "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%'"))
            cols = [r[1] for r in conn.execute("PRAGMA table_info(projects)")]
            return "0|%s|%s" % (",".join(tables), ",".join(cols))
        finally:
            conn.close()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
