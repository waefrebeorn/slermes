'''twin for hermes_cli/mcp_security.py:_inline_script.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_security.py"
    PY_FN = "_inline_script"
    C_FN = "mcs32_inline_script_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_security")
        return mod._inline_script(fx.get("args"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
