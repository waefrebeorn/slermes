"""twin for agent/agent_init.py:_record_codex_gpt55_autoraise_notice (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init_compression_notice.py"
    PY_FN = "_record_codex_gpt55_autoraise_notice"
    C_FN = "agent_agent_init_u_record_codex_gpt55_autoraise_notice"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
