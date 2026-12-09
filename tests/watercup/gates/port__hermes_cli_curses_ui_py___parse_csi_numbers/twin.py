'''twin for hermes_cli/curses_ui.py:_parse_csi_numbers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/curses_ui.py"
    PY_FN = "_parse_csi_numbers"
    C_FN = "cu25_parse_csi_numbers_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.curses_ui")
        return ",".join(str(x) for x in mod._parse_csi_numbers(fx.get("raw") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
