"""twin for gateway/run.py:_consume_pending_turn_sidecar_notes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_agent_cache.py"
    PY_FN = "_consume_pending_turn_sidecar_notes"
    C_FN = "_consume_pending_turn_sidecar_notes"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
