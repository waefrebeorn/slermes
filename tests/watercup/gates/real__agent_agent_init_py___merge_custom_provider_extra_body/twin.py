"""twin for agent/agent_init.py:_merge_custom_provider_extra_body -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init.py"
    PY_FN = "_merge_custom_provider_extra_body"
    C_FN = "agi_merge_custom_provider_extra_body"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
