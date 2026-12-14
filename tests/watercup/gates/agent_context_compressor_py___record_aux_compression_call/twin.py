"""twin for agent/context_compressor.py:_record_aux_compression_call (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor_telemetry.py"
    PY_FN = "_record_aux_compression_call"
    C_FN = "ctxc_u_record_aux_compression_call"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
