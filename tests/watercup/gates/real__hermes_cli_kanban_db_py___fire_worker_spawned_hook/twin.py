'''twin for batch427:_fire_worker_spawned_hook.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_fire_worker_spawned_hook'
    C_FN = 'cc427_fire_worker_spawned_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _cap = {}
        _o1 = getattr(mod, '_kanban_observer_consumed', None)
        if _o1 is not None:
            mod._kanban_observer_consumed = lambda ev: bool(fx.get('consumed'))
        _o2 = getattr(mod, '_fire_kanban_lifecycle_hook', None)
        if _o2 is not None:
            def _fake(name, task_id, **kw):
                _cap['name'] = name
                _cap['task_id'] = task_id
                _cap.update(kw)
            mod._fire_kanban_lifecycle_hook = _fake
        _o3 = getattr(mod, 'get_current_board', None)
        if _o3 is not None:
            mod.get_current_board = lambda: fx.get('current_board')
        _o4 = getattr(mod, '_current_run_id', None)
        if _o4 is not None:
            mod._current_run_id = lambda conn, tid: fx.get('run_id')
        _task = _types.SimpleNamespace(id=fx.get('task_id') or '', assignee=fx.get('assignee') or '')
        try:
            mod._fire_worker_spawned_hook(object(), _task, fx.get('workspace') or '', fx.get('pid'), board=fx.get('board'))
            if not fx.get('consumed'):
                return 'SKIPPED'
            _run = _cap.get('run_id')
            _wp = _cap.get('worker_pid')
            return f"{_cap.get('name')}|{_cap.get('task_id')}|{_cap.get('board')}|{_cap.get('assignee')}|{_run if _run is not None else 'None'}|{_wp if _wp is not None else 'None'}|{_cap.get('workspace_path')}"
        finally:
            if _o1 is not None:
                mod._kanban_observer_consumed = _o1
            if _o2 is not None:
                mod._fire_kanban_lifecycle_hook = _o2
            if _o3 is not None:
                mod.get_current_board = _o3
            if _o4 is not None:
                mod._current_run_id = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
