"""twin: _normalize_codex_response."""
import json as _j
from types import SimpleNamespace as _NS
from watercup_twin_runtime import TwinBase
def _ns(v):
    if isinstance(v, dict): return _NS(**{k: _ns(x) for k, x in v.items()})
    if isinstance(v, list): return [_ns(x) for x in v]
    return v
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_normalize_codex_response"
    C_FN = "normalize_codex_response"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        return self._fn(_ns(d.get("response")), issuer_kind=d.get("issuer_kind"), issuer_model=d.get("issuer_model"), recover_leaked_tool_call=d.get("recover", True))
    def norm(self, c, result):
        msg, finish = result
        tcs = []
        for tc in (msg.tool_calls or []):
            tcs.append({"id": tc.id, "call_id": tc.call_id, "response_item_id": tc.response_item_id, "type": tc.type, "function": {"name": tc.function.name, "arguments": tc.function.arguments}, "_codex_output_index": tc._codex_output_index})
        rendered = {"content": msg.content, "reasoning": msg.reasoning or "", "tool_calls": tcs, "codex_reasoning_items": msg.codex_reasoning_items or [], "codex_message_items": msg.codex_message_items or [], "finish_reason": finish}
        c.valstr(_j.dumps(rendered, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
