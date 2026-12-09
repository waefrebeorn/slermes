'''twin for hermes_cli/kanban_db.py:_resolve_rate_limit_cooldown_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_resolve_rate_limit_cooldown_seconds"
    C_FN = "kb_env_int_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db")
        name = "HERMES_KANBAN_RATE_LIMIT_COOLDOWN_SECONDS"
        had = name in _os.environ
        old = _os.environ.get(name)
        if fx.get("raw") is None:
            _os.environ.pop(name, None)
        else:
            _os.environ[name] = fx["raw"]
        try:
            return str(mod._resolve_rate_limit_cooldown_seconds())
        finally:
            if had:
                _os.environ[name] = old
            else:
                _os.environ.pop(name, None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
