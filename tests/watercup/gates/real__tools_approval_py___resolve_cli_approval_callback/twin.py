"""twin for tools/approval.py:_resolve_cli_approval_callback (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "_resolve_cli_approval_callback"
    C_FN = "_resolve_cli_approval_callback"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
