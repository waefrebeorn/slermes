"""twin for tools/clarify_gateway.py:_coerce_text_response (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/clarify_gateway.py"
    PY_FN = "_coerce_text_response"
    C_FN = "_coerce_text_response"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
