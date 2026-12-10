'''twin for tools/managed_tool_gateway.py:_read_user_token_override.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/managed_tool_gateway.py'
    PY_FN = '_read_user_token_override'
    C_FN = 'mtg46_read_user_token_override_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import agent.secret_scope as _ss
        _o1 = _ss.get_secret
        def _gs(k):
            if fx.get("scoped_raises_unscoped"):
                raise _ss.UnscopedSecretError("unscoped")
            return fx.get("scoped")
        _ss.get_secret = _gs
        _o2 = _os.getenv
        _os.getenv = lambda k, d=None: fx.get("env") if k == "TOOL_GATEWAY_USER_TOKEN" else d
        try:
            r = mod._read_user_token_override()
        finally:
            _ss.get_secret = _o1
            _os.getenv = _o2
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
