"""twin for tools/file_operations_search.py:_modified_rg_capability_error -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_search.py"
    PY_FN = "_modified_rg_capability_error"
    C_FN = "modified_rg_capability_error"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
