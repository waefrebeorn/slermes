'''twin for hermes_state.py:_normalize_telegram_topic_profile_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_state.py"
    PY_FN = "_normalize_telegram_topic_profile_name"
    C_FN = "pst40_normalize_telegram_topic_profile_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from persistence.sqlite.conversation._store.telegram import _normalize_telegram_topic_profile_name as _nz
        return _nz(fx.get("profile_name"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
