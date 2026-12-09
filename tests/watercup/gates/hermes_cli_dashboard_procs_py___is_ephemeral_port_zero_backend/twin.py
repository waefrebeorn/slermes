'''twin for hermes_cli/dashboard_procs.py:_is_ephemeral_port_zero_backend.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_procs.py"
    PY_FN = "_is_ephemeral_port_zero_backend"
    C_FN = "dp_is_ephemeral_port_zero_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_procs")
        return "true" if mod._is_ephemeral_port_zero_backend(fx.get("argv") or []) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
