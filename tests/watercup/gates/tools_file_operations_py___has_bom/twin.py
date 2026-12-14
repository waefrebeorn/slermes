"""twin for tools/file_operations.py:_has_bom (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_common.py"
    PY_FN = "_has_bom"
    C_FN = "file_ops_has_bom"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
