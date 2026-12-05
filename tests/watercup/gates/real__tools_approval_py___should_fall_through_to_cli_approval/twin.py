"""twin for tools/approval.py:_should_fall_through_to_cli_approval (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "_should_fall_through_to_cli_approval"
    C_FN = "_should_fall_through_to_cli_approval"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
