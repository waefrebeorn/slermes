"""twin: _default_new_file_mode."""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_default_new_file_mode"
    C_FN = "default_new_file_mode"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        return self._fn()
    def norm(self, c, result):
        c.valstr("null" if result is None else str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
