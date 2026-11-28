"""twin: agent.agent_init._custom_provider_runtime_ids, LIVE.

The reference returns a set; the runner's contract renders sets as SORTED arrays on both sides, so the
twin dumps sorted() compatctly to match the C builder byte for byte.
"""
import json as _j
import agent.agent_init as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init.py"
    PY_FN = "_custom_provider_runtime_ids"
    C_FN = "agent_agent_init_u_custom_provider_runtime_ids"
    def call(self, inp, inputs, idx=0):
        return self._fn(inp)
    def norm(self, c, result):
        c.valstr(_j.dumps(sorted(result), separators=(",", ":")))
_t=_Twin(); trace=_t.trace; run=_t.run
