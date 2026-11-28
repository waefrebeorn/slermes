"""twin: hermes_cli.banner._format_context_length, LIVE."""
import hermes_cli.banner as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/banner.py"
    PY_FN = "_format_context_length"
    C_FN = "banner_format_context_length"
    def call(self, inp, inputs, idx=0):
        return self._fn(int(inp))
    def norm(self, c, result):
        c.valstr(result)
_t=_Twin(); trace=_t.trace; run=_t.run
