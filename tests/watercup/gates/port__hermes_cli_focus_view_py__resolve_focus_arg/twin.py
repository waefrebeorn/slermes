'''twin for hermes_cli/focus_view.py:resolve_focus_arg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/focus_view.py"
    PY_FN = "resolve_focus_arg"
    C_FN = "fv26_resolve_focus_arg_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.focus_view")
        _a, _t = mod.resolve_focus_arg(fx.get("arg") or "", bool(fx.get("current")))
        return "%s|%s" % (_a, "null" if _t is None else ("true" if _t else "false"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
