'''twin for batch420:_termux_should_prefetch_update_check.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_termux_should_prefetch_update_check'
    C_FN = 'cc420_prefetch_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _o_environ = dict(_os.environ)
        if fx.get('env_val') is not None:
            _os.environ['HERMES_TERMUX_PREFETCH_UPDATES'] = fx.get('env_val')
        else:
            _os.environ.pop('HERMES_TERMUX_PREFETCH_UPDATES', None)
        _o1 = getattr(mod, '_is_termux_startup_environment', None)
        if _o1 is not None:
            mod._is_termux_startup_environment = lambda *a, **kw: bool(fx.get('is_termux'))
        try:
            return str(mod._termux_should_prefetch_update_check())
        finally:
            _os.environ.clear(); _os.environ.update(_o_environ)
            if _o1 is not None:
                mod._is_termux_startup_environment = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
