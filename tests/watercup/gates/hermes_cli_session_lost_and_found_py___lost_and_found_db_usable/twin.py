"""twin for hermes_cli/session_lost_and_found.py:_lost_and_found_db_usable (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/admin/_lost_and_found.py"
    PY_FN = "_lost_and_found_db_usable"
    C_FN = "laf_lost_and_found_db_usable"

    def call(self, inp, inputs, idx=0):
        # The fn takes a Path; the shared walker handed it the
        # raw string (and this twin's PY_MODULE pointed at a
        # nonexistent hermes_cli/session_lost_and_found.py --
        # the fn lives in persistence/sqlite/admin/). Fixture
        # {"kind": absent|empty|table} materializes a temp file.
        import json as _json
        import sqlite3 as _sq
        import tempfile
        from pathlib import Path as _P
        fx = _json.loads(inp)
        kind = fx.get("kind") or "absent"
        d = _P(tempfile.mkdtemp(prefix="wc_laf_"))
        p = d / "lf.db"
        if kind == "empty":
            p.touch()
        elif kind == "table":
            c = _sq.connect(str(p))
            c.execute("CREATE TABLE t(x)")
            c.commit()
            c.close()
        return self._fn(p)

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
