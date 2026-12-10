'''twin for hermes_cli/partial_compress.py:split_history_for_partial_compress.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/partial_compress.py"
    PY_FN = "split_history_for_partial_compress"
    C_FN = "pc35_split_history_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.partial_compress")
        _h, _t = mod.split_history_for_partial_compress(fx.get("history") or [], fx.get("keep_last") or 0)
        return _json.dumps(_h) + "|" + _json.dumps(_t)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
