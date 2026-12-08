"""twin: classify_responses_route."""
import json as _j
from types import SimpleNamespace as _NS
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "classify_responses_route"
    C_FN = "classify_responses_route"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(_NS(provider=d.get("provider"), base_url=d.get("base_url", ""), _base_url_hostname=d.get("hostname"), _base_url_lower=d.get("lower")))
    def norm(self, c, result):
        e = result.endpoint
        c.valstr(_j.dumps({"is_codex_backend": result.is_codex_backend, "is_xai_responses": result.is_xai_responses, "endpoint": {"replay_item_ids": e.replay_item_ids, "prompt_cache_key": e.prompt_cache_key, "issuer_kind": e.issuer_kind, "native_compaction": e.native_compaction, "profile_reasoning": e.profile_reasoning}}, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
