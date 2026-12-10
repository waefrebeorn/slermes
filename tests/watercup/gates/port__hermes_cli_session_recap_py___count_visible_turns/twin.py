'''twin for hermes_cli/session_recap.py:_count_visible_turns.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_recap.py"
    PY_FN = "_count_visible_turns"
    C_FN = "sr36_count_visible_turns_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.session_recap")
        _u, _a, _t = mod._count_visible_turns(fx.get("messages") or [])
        return "%s|%s|%s" % (_u, _a, _t)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
