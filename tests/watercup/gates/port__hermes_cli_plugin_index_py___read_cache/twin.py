"""twin for agent/image_token_cost.py:_read_cache -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/image_token_cost.py"
    PY_FN = "_read_cache"
    C_FN = "skills_hub_read_cache"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
