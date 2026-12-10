'''twin for batch253:_profile_scope.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_profile_scope'
    C_FN = 'cc253_profile_scope_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _calls = []
        def _fake_scope(home):
            _calls.append(str(home))
            return ('scope', str(home))
        _saved_mods = {}
        def _install(name, **attrs):
            _saved_mods[name] = _sys.modules.get(name)
            _m = _types.ModuleType(name)
            for _k, _v in attrs.items():
                setattr(_m, _k, _v)
            _sys.modules[name] = _m
            return _m
        def _active():
            if fx.get('active_raises'):
                raise RuntimeError('boom')
            return bool(fx.get('multiplex_active'))
        _install('agent.secret_scope', is_multiplex_active=_active)
        _install('gateway.run', _profile_runtime_scope=_fake_scope)
        import hermes_constants as _hc
        import hermes_cli.profiles as _prof
        _o1 = getattr(_hc, 'get_hermes_home', None)
        _o2 = getattr(_prof, 'get_profile_dir', None)
        if _o1 is not None:
            _hc.get_hermes_home = lambda: _pl.Path(fx.get('home_str') or '')
        if _o2 is not None:
            _prof.get_profile_dir = lambda p: _pl.Path(fx.get('profile_dir') or '')
        try:
            _r = mod.APIServerAdapter._profile_scope(fx.get('profile'))
            if _calls:
                return f"scope:{_calls[0]}"
            return 'nullcontext'
        finally:
            for _n, _old in _saved_mods.items():
                if _old is None:
                    _sys.modules.pop(_n, None)
                else:
                    _sys.modules[_n] = _old
            if _o1 is not None:
                _hc.get_hermes_home = _o1
            if _o2 is not None:
                _prof.get_profile_dir = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
