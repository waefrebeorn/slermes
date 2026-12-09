'''twin for hermes_cli/focus_view.py:normalize_tool_progress_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/focus_view.py"
    PY_FN = "normalize_tool_progress_mode"
    C_FN = "fv26_normalize_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.focus_view")
        _d = fx.get("default")
        return mod.normalize_tool_progress_mode(fx.get("mode"), "all" if _d is None else _d)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
