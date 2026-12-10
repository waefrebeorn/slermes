'''twin for hermes_cli/logs.py:_line_matches_component.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/logs.py"
    PY_FN = "_line_matches_component"
    C_FN = "lg32_line_matches_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.logs")
        return "true" if mod._line_matches_component(fx.get("line") or "", fx.get("prefixes") or []) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
