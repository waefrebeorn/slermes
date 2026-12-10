'''twin for hermes_cli/kanban_db.py:_parents_satisfied.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_parents_satisfied"
    C_FN = "kb30_parents_satisfied_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf, os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _fd, _path = _tf.mkstemp(suffix=".db")
        _os.close(_fd)
        try:
            _conn = _sq.connect(_path)
            _conn.row_factory = _sq.Row
            _conn.execute("CREATE TABLE tasks (id TEXT PRIMARY KEY, status TEXT)")
            _conn.execute("CREATE TABLE task_links (parent_id TEXT, child_id TEXT)")
            for _sid, _st in (fx.get("statuses") or {}).items():
                _conn.execute("INSERT INTO tasks VALUES (?,?)", (_sid, _st))
            for _p, _c in fx.get("links") or []:
                _conn.execute("INSERT INTO task_links VALUES (?,?)", (_p, _c))
            _conn.commit()
            return "true" if mod._parents_satisfied(_conn, fx.get("task_id") or "") else "false"
        finally:
            try:
                _conn.close()
            except Exception:
                pass
            _os.unlink(_path)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
