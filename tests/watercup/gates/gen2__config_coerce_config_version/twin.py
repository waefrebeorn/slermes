"""generated twin (gen2) for hermes_cli/config_version_stamp.py:_coerce_config_version"""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_version_stamp.py"
    PY_FN = "_coerce_config_version"
    C_FN = "config_coerce_config_version"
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
