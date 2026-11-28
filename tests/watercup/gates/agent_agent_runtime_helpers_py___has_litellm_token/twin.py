"""twin: agent.agent_runtime_helpers._has_litellm_token, LIVE (two args)."""
import agent.agent_runtime_helpers as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_has_litellm_token"
    C_FN = "agent_runtime_helpers__has_litellm_token"
    def call(self, inp, inputs, idx=0):
        value, _, delims = inp.partition("|")
        return self._fn(value, delims)
    def norm(self, c, result):
        c.valstr("1" if result else "0")
_t=_Twin(); trace=_t.trace; run=_t.run
