'''twin for hermes_cli/loops.py:LoopState.cadence_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "LoopState.cadence_label"
    C_FN = "lp32_cadence_label_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.loops")
        _st = mod.LoopState.from_json(_json.dumps(fx.get("state")))
        return _st.cadence_label()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
