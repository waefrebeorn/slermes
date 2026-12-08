"""twin: _set_config_path_value."""
import copy as _cp
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_set_config_path_value"
    C_FN = "w12_backuprest_0cd8e1_set_config_path_value"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        data = _cp.deepcopy(d.get("data"))
        self._fn(data, tuple(d.get("dotted") or []), d.get("value"))
        return data
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
