'''twin for hermes_cli/kanban_db.py:task_age.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "task_age"
    C_FN = "kb31_task_age_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types, time as _time
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _t = fx.get("task") or {}
        _task = _types.SimpleNamespace(created_at=_t.get("created_at"), started_at=_t.get("started_at"), completed_at=_t.get("completed_at"))
        _orig = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        try:
            return _json.dumps(mod.task_age(_task))
        finally:
            mod.time.time = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
