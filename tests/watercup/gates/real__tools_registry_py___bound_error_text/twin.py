"""twin for tools/registry.py:_bound_error_text: hex of the bounded bytes, matching the harness."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_bound_error_text"
    C_FN = "registry_bound_error_text"

    def norm(self, c, result):
        c.valstr(result.encode("utf-8").hex() if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
