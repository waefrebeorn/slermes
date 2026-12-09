'''twin for hermes_cli/dashboard_procs.py:_profile_key_for_respawn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_procs.py"
    PY_FN = "_profile_key_for_respawn"
    C_FN = "dp26_profile_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_procs")
        return mod._profile_key_for_respawn(fx.get("argv") or [], fx.get("hermes_home"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
