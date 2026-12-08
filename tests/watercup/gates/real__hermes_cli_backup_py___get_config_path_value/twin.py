"""twin: _get_config_path_value."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_get_config_path_value"
    C_FN = "w12_backuprest_0cd8e1_get_config_path_value"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(d.get("data"), tuple(d.get("dotted") or []))
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
