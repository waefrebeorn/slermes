'''twin for batch253:_resolve_request_profile.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_resolve_request_profile'
    C_FN = 'cc253_resolve_profile_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import hermes_cli.profiles as _prof
        _saved = {}
        def _patch(mod, name, fn):
            _saved[name] = getattr(mod, name, None)
            setattr(mod, name, fn)
        _patch(_prof, 'profile_matches_home', lambda p: bool(fx.get('names_served')))
        def _pexists(name):
            if fx.get('handle_raises'):
                raise RuntimeError('boom')
            return not bool(fx.get('handle_free'))
        _patch(_prof, 'profile_exists', _pexists)
        def _pts(multiplex=False):
            if fx.get('serve_raises'):
                raise RuntimeError('boom')
            return [(n, None) for n in (fx.get('served_profiles') or [])]
        _patch(_prof, 'profiles_to_serve', _pts)
        _patch(_prof, 'normalize_profile_name', lambda n: fx.get('normalized') or '')
        _adapter = _types.SimpleNamespace(
            gateway_runner=_types.SimpleNamespace(
                config=_types.SimpleNamespace(multiplex_profiles=bool(fx.get('multiplex')))))
        _request = _types.SimpleNamespace(match_info={'profile': fx.get('raw_profile')})
        try:
            _r = mod.APIServerAdapter._resolve_request_profile(_adapter, _request)
            if _r is None:
                return 'None'
            if _r is mod._PROFILE_REJECTED:
                return 'REJECTED'
            return str(_r)
        finally:
            for _k, _v in _saved.items():
                if _v is not None:
                    setattr(_prof, _k, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
