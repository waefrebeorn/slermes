'''twin for hermes_cli/dashboard_procs.py:_dashboard_subcommand_index.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_procs.py"
    PY_FN = "_dashboard_subcommand_index"
    C_FN = "dp_subcommand_index_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_procs")
        r = mod._dashboard_subcommand_index(fx.get("argv") or [])
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
