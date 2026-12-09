'''twin for hermes_cli/focus_view.py:would_display_tool_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/focus_view.py"
    PY_FN = "would_display_tool_line"
    C_FN = "fv26_would_display_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.focus_view")
        return "true" if mod.would_display_tool_line(fx.get("mode"), fx.get("function_name") or "", fx.get("last_tool_name")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
