"""twin for hermes_cli/models.py:_fetch_deepinfra_pricing (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models_pricing.py"
    PY_FN = "_fetch_deepinfra_pricing"
    C_FN = "_fetch_deepinfra_pricing"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
