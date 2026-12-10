'''twin for hermes_cli/kanban_db.py:_landing_status_after_parents.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_landing_status_after_parents'
    C_FN = 'kb73_landing_status_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sqlite3 as _sq
        _conn = _sq.connect(':memory:')
        _conn.row_factory = _sq.Row
        _conn.execute("CREATE TABLE tasks (id TEXT, status TEXT, current_run_id INTEGER)")
        _conn.execute("CREATE TABLE task_links (parent_id TEXT, child_id TEXT)")
        _conn.execute("INSERT INTO tasks VALUES ('t1', 'todo', ?)", (fx.get('current_run_id'),))
        for _i, _p in enumerate(fx.get('parents') or []):
            _conn.execute("INSERT INTO tasks VALUES (?, ?, NULL)", (f'p{_i}', _p.get('status') if isinstance(_p, dict) else None))
            _conn.execute("INSERT INTO task_links VALUES (?, 't1')", (f'p{_i}',))
        return self._mod._landing_status_after_parents(_conn, 't1')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
