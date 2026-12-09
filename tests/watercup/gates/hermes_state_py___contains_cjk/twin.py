'''twin for persistence/sqlite/conversation/_store/search.py:_contains_cjk.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/search.py"
    PY_FN = "_contains_cjk"
    C_FN = "sr_contains_cjk_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("persistence.sqlite.conversation._store.search")
        return "true" if mod._contains_cjk(fx.get("text") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
