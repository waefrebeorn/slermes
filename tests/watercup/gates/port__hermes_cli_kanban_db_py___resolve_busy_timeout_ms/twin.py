'''twin for hermes_cli/kanban_db_connect.py:_resolve_busy_timeout_ms.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_connect.py"
    PY_FN = "_resolve_busy_timeout_ms"
    C_FN = "kbc30_resolve_busy_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db_connect")
        _orig = _os.environ.get("HERMES_KANBAN_BUSY_TIMEOUT_MS")
        if fx.get("env_value") is None:
            _os.environ.pop("HERMES_KANBAN_BUSY_TIMEOUT_MS", None)
        else:
            _os.environ["HERMES_KANBAN_BUSY_TIMEOUT_MS"] = fx.get("env_value")
        try:
            return str(mod._resolve_busy_timeout_ms())
        finally:
            if _orig is None:
                _os.environ.pop("HERMES_KANBAN_BUSY_TIMEOUT_MS", None)
            else:
                _os.environ["HERMES_KANBAN_BUSY_TIMEOUT_MS"] = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
