"""twin for tools/clarify_gateway.py:wait_for_response (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/clarify_gateway.py"
    PY_FN = "wait_for_response"
    C_FN = "cli_tools_clarify_gateway_resolve_gateway_clarify"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
