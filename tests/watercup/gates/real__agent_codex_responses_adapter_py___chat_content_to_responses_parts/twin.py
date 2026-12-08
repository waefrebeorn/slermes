"""twin: _chat_content_to_responses_parts."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_chat_content_to_responses_parts"
    C_FN = "chat_content_to_responses_parts"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(d.get("content"), role=d.get("role", "user"))
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
