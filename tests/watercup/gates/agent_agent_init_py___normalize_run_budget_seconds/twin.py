"""twin: agent.agent_init._normalize_run_budget_seconds, LIVE.

The C renders a present value with %.17g, so the twin formats with .17g too: both sides then agree on
any double instead of only on values whose repr happens to be short.
"""
import agent.agent_init as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init.py"
    PY_FN = "_normalize_run_budget_seconds"
    C_FN = "agent_agent_init_u_normalize_run_budget_seconds"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        return self._fn(inp)
    def norm(self, c, result):
        c.valstr("null" if result is None else "%.17g" % float(result))
_t=_Twin(); trace=_t.trace; run=_t.run
