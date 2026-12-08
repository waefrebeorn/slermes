"""twin: _neutralize_harmony_tokens."""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_neutralize_harmony_tokens"
    C_FN = "crx_neutralize_harmony_tokens"
    def norm(self, c, result):
        c.valstr(str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
