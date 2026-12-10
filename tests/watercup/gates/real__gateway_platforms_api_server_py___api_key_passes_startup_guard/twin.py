'''twin for batch252:_api_key_passes_startup_guard.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_api_key_passes_startup_guard'
    C_FN = 'cc252_guard_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        import hermes_cli.auth as _auth
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._api_key = fx.get('api_key')
        _obj._host = fx.get('host') or ''
        try:
            _obj.name = fx.get('name') or ''
        except Exception:
            pass
        _logs = []
        class _L:
            def error(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _o1 = getattr(mod, 'logger', None)
        mod.logger = _L()
        _o2 = getattr(_auth, 'has_usable_secret', None)
        _had_mod = 'hermes_cli.auth' in _sys.modules
        _old_mod = _sys.modules.get('hermes_cli.auth')
        if fx.get('import_raises'):
            _broken = _types.ModuleType('hermes_cli.auth')
            def _ga(name):
                raise RuntimeError('boom')
            _broken.__getattr__ = _ga
            _sys.modules['hermes_cli.auth'] = _broken
        elif _o2 is not None:
            _auth.has_usable_secret = lambda secret, min_length=0: bool(fx.get('usable'))
        try:
            _r = _obj._api_key_passes_startup_guard()
            return f"{_r}|{_j.dumps(_logs, sort_keys=True, ensure_ascii=True)}"
        finally:
            mod.logger = _o1 if _o1 is not None else mod.logger
            if fx.get('import_raises'):
                if _had_mod:
                    _sys.modules['hermes_cli.auth'] = _old_mod
                else:
                    _sys.modules.pop('hermes_cli.auth', None)
            elif _o2 is not None:
                _auth.has_usable_secret = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
