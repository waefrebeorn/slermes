"""twin for tools/skills_hub_clawhub.py:_query_terms — real VALUE comparison."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_clawhub.py"
    PY_FN = "_query_terms"
    C_FN = "sh_query_terms_json"

    def call(self, inp, inputs, idx=0):
        r = self._mod._query_terms(inp)
        return _j.dumps(list(r), separators=(",", ":"))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
