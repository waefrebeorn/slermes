"""twin for tools/file_operations.py:_maybe_lsp_diagnostics (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_lint.py"
    PY_FN = "_maybe_lsp_diagnostics"
    C_FN = "fo_maybe_lsp_diagnostics"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
