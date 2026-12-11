'''twin for batch417:_tenv.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_tenv'
    C_FN = 'cc417_tenv_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, sys as _sys, types as _types
        _o_environ = dict(_os.environ)
        if fx.get('env_val') is not None:
            _os.environ[fx.get('name') or ''] = fx.get('env_val')
        else:
            _os.environ.pop(fx.get('name') or '', None)
        _o1 = _sys.modules.get('terminal_backends.terminal_scope')
        _fake = _types.ModuleType('terminal_backends.terminal_scope')
        _fake.terminal_env = lambda key, default='': fx.get('scoped') if fx.get('scoped') is not None else _os.getenv(key, default)
        if fx.get('import_raises'):
            _sys.modules['terminal_backends.terminal_scope'] = None
        else:
            _sys.modules['terminal_backends.terminal_scope'] = _fake
        try:
            return mod._tenv(fx.get('name') or '', fx.get('default') or '')
        finally:
            _os.environ.clear(); _os.environ.update(_o_environ)
            if _o1 is None:
                _sys.modules.pop('terminal_backends.terminal_scope', None)
            else:
                _sys.modules['terminal_backends.terminal_scope'] = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
