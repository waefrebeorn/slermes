'''twin for hermes_cli/debug.py:_extract_paste_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/debug.py"
    PY_FN = "_extract_paste_id"
    C_FN = "dbg26_extract_paste_id_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.debug")
        r = mod._extract_paste_id(fx.get("url") or "")
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
