'''twin for hermes_cli/context_switch_guard.py:_append_warning.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/context_switch_guard.py"
    PY_FN = "_append_warning"
    C_FN = "csg25_append_warning_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.context_switch_guard")
        _r = _types.SimpleNamespace(warning_message=fx.get("warning_message"))
        mod._append_warning(_r, fx.get("text") or "")
        return _r.warning_message or "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
