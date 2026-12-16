"""twin for agent/auxiliary_client.py:_is_invalid_aux_response_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client_port.py"
    PY_FN = "_is_invalid_aux_response_error"
    C_FN = "aux__is_invalid_aux_response_error"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
