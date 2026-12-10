'''twin for tools/managed_tool_gateway.py:_read_nous_provider_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/managed_tool_gateway.py'
    PY_FN = '_read_nous_provider_state'
    C_FN = 'mtg46_read_nous_provider_state_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import hermes_cli.auth as _ha
        import hermes_cli.anon_auth as _aa
        _o1 = getattr(_ha, "get_provider_auth_state", None)
        _o2 = getattr(_aa, "is_guest_state", None)
        _o3 = getattr(_aa, "guest_allowed", None)
        def _gps(p):
            if fx.get("raises"):
                raise RuntimeError("auth boom")
            return fx.get("state")
        if _o1 is not None:
            _ha.get_provider_auth_state = _gps
        if _o2 is not None:
            _aa.is_guest_state = lambda s: bool(fx.get("is_guest"))
        if _o3 is not None:
            _aa.guest_allowed = lambda: bool(fx.get("guest_allowed"))
        try:
            r = mod._read_nous_provider_state()
        finally:
            if _o1 is not None:
                _ha.get_provider_auth_state = _o1
            if _o2 is not None:
                _aa.is_guest_state = _o2
            if _o3 is not None:
                _aa.guest_allowed = _o3
        return _json.dumps(r) if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
