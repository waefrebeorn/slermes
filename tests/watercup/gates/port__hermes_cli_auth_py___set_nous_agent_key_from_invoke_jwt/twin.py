"""twin for hermes_cli/auth.py:_set_nous_agent_key_from_invoke_jwt."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_set_nous_agent_key_from_invoke_jwt'
    C_FN = 'auth63_set_agent_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        import copy as _copy
        import time as _time
        from datetime import datetime as _RealDT
        import hermes_cli.auth_nous as _nm
        class _FakeDT:
            @staticmethod
            def now(tz=None):
                return _NS(isoformat=lambda: fx.get('now_iso') or '')
            @staticmethod
            def fromtimestamp(ts, tz=None):
                return _RealDT.fromtimestamp(ts, tz=tz)
        from types import SimpleNamespace as _NS
        _odt = _nm.datetime
        _ot = _time.time
        _otr = _nm._oauth_trace
        _nm.datetime = _FakeDT
        _time.time = lambda: float(fx.get('now') or 0)
        _nm._oauth_trace = lambda *a, **k: None
        state = _copy.deepcopy(fx.get('state') or {})
        try:
            _nm._set_nous_agent_key_from_invoke_jwt(state, obtained_at=fx.get('obtained_at'))
        finally:
            _nm.datetime = _odt
            _time.time = _ot
            _nm._oauth_trace = _otr
        return state

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
