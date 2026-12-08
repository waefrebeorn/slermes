"""twin: _in_excluded_root_dir."""
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "_in_excluded_root_dir"
    C_FN = "in_excluded_root_dir"
    def call(self, inp, inputs, idx=0):
        return self._fn(_Path(inp))
    def norm(self, c, result):
        c.valstr("true" if result else "false")
_t = _Twin(); trace = _t.trace; run = _t.run
