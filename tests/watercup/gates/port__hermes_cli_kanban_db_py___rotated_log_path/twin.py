'''twin for hermes_cli/kanban_worker_log.py:_rotated_log_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_worker_log.py"
    PY_FN = "_rotated_log_path"
    C_FN = "kb30w_rotated_log_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.kanban_worker_log")
        return str(mod._rotated_log_path(_P(fx.get("log_path") or ""), fx.get("generation") or 0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
