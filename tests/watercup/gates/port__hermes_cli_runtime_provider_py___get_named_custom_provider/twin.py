"""twin for hermes_cli/runtime_provider.py:_get_named_custom_provider (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/runtime_provider_custom.py"
    PY_FN = "_get_named_custom_provider"
    C_FN = "_get_named_custom_provider"

    def norm(self, c, result):
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run
