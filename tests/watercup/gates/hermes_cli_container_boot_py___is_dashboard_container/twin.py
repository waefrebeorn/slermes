'''twin for hermes_cli/container_boot.py:_is_dashboard_container.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/container_boot.py"
    PY_FN = "_is_dashboard_container"
    C_FN = "cbt_is_dashboard_container_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.container_boot")
        return "true" if mod._is_dashboard_container(fx.get("argv") or []) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
