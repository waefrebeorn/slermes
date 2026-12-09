'''twin for gateway/session.py:_session_key_namespace.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/session.py"
    PY_FN = "_session_key_namespace"
    C_FN = "gsess_key_namespace_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.session")
        return mod._session_key_namespace(fx.get("profile"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
