"""twin: _count_session_rows."""
import json as _j, os, sqlite3, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_count_session_rows"
    C_FN = "count_session_rows"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = tempfile.mkdtemp()
        p = _Path(td) / "state.db"
        kind = d.get("kind", "missing")
        if kind == "db":
            conn = sqlite3.connect(str(p))
            conn.execute("CREATE TABLE sessions(id INTEGER)")
            conn.execute("CREATE TABLE messages(id INTEGER)")
            conn.executemany("INSERT INTO sessions VALUES(1)", [()] * int(d.get("sessions", 0)))
            conn.executemany("INSERT INTO messages VALUES(1)", [()] * int(d.get("messages", 0)))
            conn.commit(); conn.close()
        elif kind == "garbage":
            p.write_bytes(b"not a sqlite file at all")
        elif kind == "empty":
            conn = sqlite3.connect(str(p)); conn.close()
        return self._fn(p)
    def norm(self, c, result):
        c.valstr("null" if result is None else "%s,%s" % (result[0], result[1]))
_t = _Twin(); trace = _t.trace; run = _t.run
