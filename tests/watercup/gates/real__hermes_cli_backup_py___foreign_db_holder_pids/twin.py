"""twin: _foreign_db_holder_pids."""
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "_foreign_db_holder_pids"
    C_FN = "foreign_db_holder_pids"
    def call(self, inp, inputs, idx=0):
        return self._fn(_Path(inp))
    def norm(self, c, result):
        c.valstr(str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
