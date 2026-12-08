"""twin: _classify_responses_issuer."""
import json as _j
from types import SimpleNamespace as _NS
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_classify_responses_issuer"
    C_FN = "classify_responses_issuer"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        ek = d.get("endpoint_kind")
        return self._fn(is_xai_responses=d.get("is_xai", False), is_codex_backend=d.get("is_codex", False), base_url=d.get("base_url"), endpoint=(_NS(issuer_kind=ek) if ek is not None else None))
    def norm(self, c, result):
        c.valstr(str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
