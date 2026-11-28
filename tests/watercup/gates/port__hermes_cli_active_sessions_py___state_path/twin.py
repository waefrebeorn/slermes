"""twin: hermes_cli.active_sessions._state_path, LIVE, with an explicit registry_home."""
import hermes_cli.active_sessions as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/active_sessions.py"
    PY_FN = "_state_path"
    C_FN = "acs_state_path_at"
    def call(self, inp, inputs, idx=0):
        return self._fn(inp)
    def norm(self, c, result):
        c.valstr(result.as_posix())
_t=_Twin(); trace=_t.trace; run=_t.run
