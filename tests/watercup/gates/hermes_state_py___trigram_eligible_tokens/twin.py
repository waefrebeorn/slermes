'''twin for persistence/sqlite/conversation/_store/search.py:_trigram_eligible_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/search.py"
    PY_FN = "_trigram_eligible_tokens"
    C_FN = "sr_trigram_ok_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("persistence.sqlite.conversation._store.search")
        return "true" if mod._trigram_eligible_tokens(fx.get("query") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
