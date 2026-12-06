"""twin for agent/turn_context.py:drop_stale_api_content (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "session_rules/turns.py"
    PY_FN = "drop_stale_api_content"
    C_FN = "agent_turn_context_drop_stale_api_content"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
