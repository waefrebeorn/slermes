'''twin for batch124:relay_instrumentation_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'relay_instrumentation_enabled'
    C_FN = 'cc124_relay_instrumentation_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _turn = None
        if fx.get('turn_present'):
            _lease_ns = _types.SimpleNamespace(
                released=bool(fx.get('lease_released')),
                profile_key=fx.get('lease_profile') or '',
                session_id=fx.get('lease_session') or '',
                host=None, session=None)
            _turn = _types.SimpleNamespace(
                relay_enabled=bool(fx.get('relay_enabled')),
                closed=bool(fx.get('closed')), lease=_lease_ns)
        _tok = mod._CURRENT_TURN.set(_turn)
        try:
            return str(mod.relay_instrumentation_enabled())
        finally:
            mod._CURRENT_TURN.reset(_tok)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
