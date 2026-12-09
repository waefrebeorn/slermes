'''twin for hermes_cli/mcp_picker.py:_format_row.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_picker.py"
    PY_FN = "_format_row"
    C_FN = "mcpk_format_row_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_picker")
        import types as _types
        row = _types.SimpleNamespace(name=fx.get("name") or "", status=fx.get("status") or "", description=fx.get("description") or "")
        return mod._format_row(row)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
