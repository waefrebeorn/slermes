"""twin: _split_responses_tool_id."""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_split_responses_tool_id"
    C_FN = "crx_split_responses_tool_id"
    def norm(self, c, result):
        c.valstr((result[0] or "") + "\t" + (result[1] or ""))
_t = _Twin(); trace = _t.trace; run = _t.run
