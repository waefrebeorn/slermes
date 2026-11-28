"""twin: hermes_cli.toolset_scope.toolset_allowed_for_platform, LIVE."""
import hermes_cli.toolset_scope as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/toolset_scope.py"
    PY_FN = "toolset_allowed_for_platform"
    C_FN = "tscope_toolset_allowed_for_platform"
    def call(self, inp, inputs, idx=0):
        ts, _, plat = inp.partition("|")
        return self._fn(ts, plat)
    def norm(self, c, result):
        c.valstr("1" if result else "0")
_t=_Twin(); trace=_t.trace; run=_t.run
