"""generated twin (gen2) for hermes_cli/curator.py:_cmd_list_unmanaged"""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/curator.py"
    PY_FN = "_cmd_list_unmanaged"
    C_FN = "curator_cmd_list_unmanaged"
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
