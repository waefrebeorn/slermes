'''twin for batch410:_terminal_scope_cwd.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/run.py'
    PY_FN = '_terminal_scope_cwd'
    C_FN = 'cc410_terminal_cwd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, sys as _sys, types as _types
        _o_environ = dict(_os.environ)
        if fx.get('env_val') is not None:
            _os.environ['TERMINAL_CWD'] = fx.get('env_val')
        _o1 = _sys.modules.get('terminal_backends.terminal_scope')
        _fake = _types.ModuleType('terminal_backends.terminal_scope')
        _fake.terminal_env = lambda key, default='': fx.get('scoped') if fx.get('scoped') is not None else _os.environ.get(key, default)
        if fx.get('import_raises'):
            _sys.modules['terminal_backends.terminal_scope'] = None
        else:
            _sys.modules['terminal_backends.terminal_scope'] = _fake
        try:
            return mod._terminal_scope_cwd(fx.get('default') or '')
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
