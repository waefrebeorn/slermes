"""twin: estimate_native_responses_preflight_tokens."""
import json as _j
from types import SimpleNamespace as _NS
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "estimate_native_responses_preflight_tokens"
    C_FN = "estimate_native_responses_preflight_tokens"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(_NS(**(d.get("agent") or {})), d.get("messages"), system_prompt=d.get("system_prompt", ""), tools=d.get("tools"))
    def norm(self, c, result):
        c.valstr("null" if result is None else str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
