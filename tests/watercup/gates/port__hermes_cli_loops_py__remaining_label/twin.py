'''twin for hermes_cli/loops.py:LoopState.remaining_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "LoopState.remaining_label"
    C_FN = "lp32_remaining_label_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import time as _time
        mod = _sys.modules.get("hermes_cli.loops")
        _st = mod.LoopState.from_json(_json.dumps(fx.get("state")))
        _orig = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        try:
            return _st.remaining_label()
        finally:
            mod.time.time = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
