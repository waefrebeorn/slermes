'''twin for batch124:active_turn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'active_turn'
    C_FN = 'cc124_active_turn_json'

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
        _opk = mod.current_profile_key
        mod.current_profile_key = lambda: fx.get('current_profile') or ''
        try:
            if _turn is not None and fx.get('host_is_runtime'):
                _sess = object()
                _turn.lease.session = _sess if fx.get('host_session_present') else None
                _host = object.__new__(mod.RelayRuntime)
                _host.get_session = lambda sid: _sess if fx.get('host_session_is_lease') else object()
                _turn.lease.host = _host
            _r = mod.active_turn(fx.get('session_id_arg'))
            return 'turn' if _r is not None else 'None'
        finally:
            mod.current_profile_key = _opk
            mod._CURRENT_TURN.reset(_tok)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
