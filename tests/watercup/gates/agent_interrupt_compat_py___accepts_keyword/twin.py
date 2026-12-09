"""twin for agent/interrupt_compat.py:_accepts_keyword (sig string exec'd;
params list mirrors it by construction of the fixture)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/interrupt_compat.py"
    PY_FN = "_accepts_keyword"
    C_FN = "ic_accepts_keyword_params"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.interrupt_compat")
        ns = {}
        exec("def _f%s:\n    pass\n" % fx.get("sig"), ns)
        return "true" if mod._accepts_keyword(ns["_f"], fx.get("name")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
