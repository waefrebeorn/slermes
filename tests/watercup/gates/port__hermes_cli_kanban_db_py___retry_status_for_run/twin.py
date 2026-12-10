'''twin for hermes_cli/kanban_db.py:_retry_status_for_run.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_retry_status_for_run'
    C_FN = 'kb73_retry_status_json'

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
        _conn.execute("CREATE TABLE task_events (id INTEGER PRIMARY KEY, task_id TEXT, kind TEXT, payload TEXT, run_id INTEGER)")
        for _ev in (fx.get('events') or []):
            _pl = _ev.get('payload') if isinstance(_ev, dict) else None
            if isinstance(_pl, dict):
                _pl = _json.dumps(_pl)
            elif _pl is not None and not isinstance(_pl, str):
                _pl = str(_pl)
            _conn.execute("INSERT INTO task_events (task_id, kind, payload, run_id) VALUES ('t1', ?, ?, ?)",
                          ((_ev.get('kind') if isinstance(_ev, dict) else None), _pl,
                           (_ev.get('run_id') if isinstance(_ev, dict) else None)))
        return self._mod._retry_status_for_run(_conn, 't1', fx.get('run_id_arg'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
