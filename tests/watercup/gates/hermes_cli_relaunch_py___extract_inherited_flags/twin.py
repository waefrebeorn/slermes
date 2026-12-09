'''twin for hermes_cli/relaunch.py:_extract_inherited_flags.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/relaunch.py"
    PY_FN = "_extract_inherited_flags"
    C_FN = "rl_extract_inherited_flags_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.relaunch")
        return ",".join(mod._extract_inherited_flags(fx.get("argv") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
