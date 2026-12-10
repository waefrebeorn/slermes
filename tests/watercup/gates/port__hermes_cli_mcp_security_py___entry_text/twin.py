'''twin for hermes_cli/mcp_security.py:_entry_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_security.py"
    PY_FN = "_entry_text"
    C_FN = "mcs32_entry_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_security")
        return mod._entry_text(fx.get("entry") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
