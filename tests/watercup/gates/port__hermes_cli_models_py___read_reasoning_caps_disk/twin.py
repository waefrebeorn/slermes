"""twin for hermes_cli/models.py:_read_reasoning_caps_disk (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models_reasoning_caps.py"
    PY_FN = "_read_reasoning_caps_disk"
    C_FN = "models_read_reasoning_caps_disk"

    def norm(self, c, result):
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run
