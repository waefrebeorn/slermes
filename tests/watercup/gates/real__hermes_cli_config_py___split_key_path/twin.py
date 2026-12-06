import json as _json
from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_split_key_path"
    C_FN = "config_py_split_key_path"
    def call(self, inp, inputs, idx=0):
        return _json.dumps(self._fn(inp))
    def norm(self, c, result):
        c.valstr(result)
_t = _Twin()
trace = _t.trace
run = _t.run
