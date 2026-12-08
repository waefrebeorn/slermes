"""twin: _canonical_call_id_from_fc."""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_canonical_call_id_from_fc"
    C_FN = "canonical_call_id_from_fc"
    def call(self, inp, inputs, idx=0):
        return self._fn(None if inp == "NULL" else inp)
    def norm(self, c, result):
        c.valstr(result or "")
_t = _Twin(); trace = _t.trace; run = _t.run
