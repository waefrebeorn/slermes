"""generated twin (gen2) for hermes_cli/azure_detect.py:_looks_like_anthropic_path"""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/azure_detect.py"
    PY_FN = "_looks_like_anthropic_path"
    C_FN = "azure_looks_like_anthropic_path"
    def call(self, inp, inputs, idx=0):
        args = _j.loads(inp)
        if not isinstance(args, list): args = [args]
        r = self._fn(*args)
        if isinstance(r, bool): return "true" if r else "false"
        if r is None: return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
