'''twin for hermes_cli/curses_ui.py:_fuzzy_score.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/curses_ui.py"
    PY_FN = "_fuzzy_score"
    C_FN = "cu25_fuzzy_score_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.curses_ui")
        r = mod._fuzzy_score(fx.get("label") or "", fx.get("query") or "")
        return "null" if r is None else repr(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
