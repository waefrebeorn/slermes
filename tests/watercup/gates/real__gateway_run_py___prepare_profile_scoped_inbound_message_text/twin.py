"""twin for gateway/run.py:_prepare_profile_scoped_inbound_message_text (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_inbound.py"
    PY_FN = "_prepare_profile_scoped_inbound_message_text"
    C_FN = "grun_u_prepare_profile_scoped_inbound_message_text"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
