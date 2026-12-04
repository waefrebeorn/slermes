"""twin for agent/auxiliary_client.py:_affordable_max_tokens_from_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_affordable_max_tokens_from_error"
    C_FN = "_affordable_max_tokens_from_error"

    def call(self, inp, inputs, idx=0):
        return self._fn(Exception(inp or ""))

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
