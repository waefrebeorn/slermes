"""twin: _preflight_codex_api_kwargs."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_preflight_codex_api_kwargs"
    C_FN = "preflight_codex_api_kwargs"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(d.get("req"), allow_stream=d.get("allow_stream", False), drop_replay_item_ids=d.get("drop", False), sanitize_harmony_tokens=d.get("sanitize", False))
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
