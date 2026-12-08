"""twin: _summarize_user_message_for_log."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_summarize_user_message_for_log"
    C_FN = "crx_summarize_user_message_for_log"
    def call(self, inp, inputs, idx=0):
        return self._fn(None if inp == "NULL" else _j.loads(inp))
    def norm(self, c, result):
        c.valstr(str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
