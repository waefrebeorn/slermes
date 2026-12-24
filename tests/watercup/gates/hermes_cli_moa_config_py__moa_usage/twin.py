"""twin for hermes_cli/moa_config.py:moa_usage — returns the constant usage string."""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/moa_config.py"
    PY_FN = "moa_usage"
    C_FN = "moa_usage"
    def call(self, inp, inputs, idx=0):
        return self._fn()
_t = _Twin()
trace = _t.trace
run = _t.run
