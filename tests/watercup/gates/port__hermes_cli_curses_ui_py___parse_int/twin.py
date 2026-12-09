'''twin for hermes_cli/curses_ui.py:_parse_int.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/curses_ui.py"
    PY_FN = "_parse_int"
    C_FN = "cu25_parse_int_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.curses_ui")
        _d = fx.get("default")
        return str(mod._parse_int(fx.get("value"), 0 if _d is None else _d))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
