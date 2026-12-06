"""twin for tools/file_operations.py:_looks_like_linter_unusable (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_lint.py"
    PY_FN = "_looks_like_linter_unusable"
    C_FN = "fo_looks_like_linter_unusable"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
