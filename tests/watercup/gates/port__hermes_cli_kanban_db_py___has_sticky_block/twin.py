'''twin for hermes_cli/kanban_db.py:_has_sticky_block.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_has_sticky_block"
    C_FN = "kb29_has_sticky_block_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8")) if "fx_hex" in inp else _json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf, os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _fd, _path = _tf.mkstemp(suffix=".db")
        _os.close(_fd)
        try:
            _conn = _sq.connect(_path)
            _conn.row_factory = _sq.Row
            _conn.execute("CREATE TABLE task_events (id INTEGER PRIMARY KEY, task_id TEXT, kind TEXT, payload TEXT)")
            for _i, _e in enumerate(fx.get("events") or [], start=1):
                _conn.execute("INSERT INTO task_events VALUES (?,?,?,?)", (_i, fx.get("task_id") or "t1", _e[0], _e[1] if len(_e) > 1 else ""))
            _conn.commit()
            _r = mod._has_sticky_block(_conn, fx.get("task_id") or "t1")
            _conn.close()
            return "true" if _r else "false"
        finally:
            _os.unlink(_path)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
