'''twin for hermes_state.py:sanitize_title.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_state.py"
    PY_FN = "sanitize_title"
    C_FN = "pst40_sanitize_title_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from persistence.sqlite.conversation._store.titles import sanitize_title as _st
        try:
            _r = _st(fx.get("title"))
            return "null" if _r is None else _r
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
