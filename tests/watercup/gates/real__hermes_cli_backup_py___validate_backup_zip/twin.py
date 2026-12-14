"""twin: _validate_backup_zip."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Z:
    def __init__(self, names): self._n = names
    def namelist(self): return list(self._n)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_validate_backup_zip"
    C_FN = "w12_backuprest_0cd8e1_validate_backup_zip"
    def call(self, inp, inputs, idx=0):
        return self._fn(_Z(_j.loads(inp)))
    # The port returns json_null(), so null is a VALUE: do not let TwinBase render None as "".
    NORM_NONE = True

    def norm(self, c, result):
        c.valstr(_j.dumps({"ok": result[0], "reason": result[1]}, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
