"""twin for agent/agent_init.py:_custom_provider_runtime_ids -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init.py"
    PY_FN = "_custom_provider_runtime_ids"
    C_FN = "agent_agent_init_u_custom_provider_runtime_ids"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
