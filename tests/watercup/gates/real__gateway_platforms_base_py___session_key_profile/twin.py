'''twin for batch243:_session_key_profile.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_session_key_profile'
    C_FN = 'cc243_session_key_profile_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, types as _types
        import gateway.session_identity as _si
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
        })
        _obj = _Sub.__new__(_Sub)
        _o1 = getattr(_si, 'identity_of', None)
        def _identity_of(source):
            if fx.get('identity_profile') is None:
                return None
            return _types.SimpleNamespace(session_key_profile=fx.get('identity_profile'))
        if _o1 is not None:
            _si.identity_of = _identity_of
        _src = _types.SimpleNamespace(profile=_copy.deepcopy(fx.get('source_profile')))
        _obj._owner_profile = _copy.deepcopy(fx.get('owner_profile'))
        if fx.get('has_store'):
            _kind = fx.get('resolver_kind') or 'missing'
            if _kind == 'raises':
                def _resolver(source):
                    raise RuntimeError('boom')
                _obj._session_store = _types.SimpleNamespace(_resolve_profile_for_key=_resolver)
            elif _kind == 'value':
                _obj._session_store = _types.SimpleNamespace(
                    _resolve_profile_for_key=lambda source: _copy.deepcopy(fx.get('resolver_result')))
            else:
                _obj._session_store = _types.SimpleNamespace()
        try:
            _r = _obj._session_key_profile(_src)
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _si.identity_of = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
