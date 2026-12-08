"""twin: _chat_messages_to_responses_input."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_chat_messages_to_responses_input"
    C_FN = "chat_messages_to_responses_input"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(d.get("messages"), is_xai_responses=d.get("is_xai", False), drop_replay_item_ids=d.get("drop", False), replay_encrypted_reasoning=d.get("replay_reasoning", True), current_issuer_kind=d.get("issuer_kind"), current_issuer_model=d.get("issuer_model"), native_compaction_eligible=d.get("eligible", False))
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
