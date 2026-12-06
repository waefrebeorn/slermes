"""twin for hermes_cli/models.py:_fetch_reasoning_caps_catalog (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models_reasoning_caps.py"
    PY_FN = "_fetch_reasoning_caps_catalog"
    C_FN = "_fetch_reasoning_caps_catalog"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
