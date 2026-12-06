"""twin for hermes_cli/doctor.py:managed_scope_check (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/doctor_config.py"
    PY_FN = "managed_scope_check"
    C_FN = "doctor_managed_scope_check"

    def norm(self, c, result):
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run
