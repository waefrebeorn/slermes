"""twin for tools/approval.py:_is_shell_token_spliced_gateway_lifecycle (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/patterns.py"
    PY_FN = "_is_shell_token_spliced_gateway_lifecycle"
    C_FN = "_is_shell_token_spliced_gateway_lifecycle"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
