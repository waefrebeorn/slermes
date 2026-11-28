"""twin: hermes_cli.session_filters.format_epoch, LIVE."""
import hermes_cli.session_filters as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_filters.py"
    PY_FN = "format_epoch"
    C_FN = "hermes_cli_session_filters_format_epoch"
    def call(self, inp, inputs, idx=0):
        return self._fn(inp)
    def norm(self, c, result):
        c.valstr(result)
_t=_Twin(); trace=_t.trace; run=_t.run
