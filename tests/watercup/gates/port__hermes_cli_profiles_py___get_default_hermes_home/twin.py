'''twin for batch381:_get_default_hermes_home.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/profiles.py'
    PY_FN = '_get_default_hermes_home'
    C_FN = 'cc381_default_home_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        import hermes_constants as _hc
        _o1 = getattr(_hc, 'get_default_hermes_root', None)
        if _o1 is not None:
            def _root_fn():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return _Path(fx.get('root') or '')
            _hc.get_default_hermes_root = _root_fn
        try:
            return str(mod._get_default_hermes_home())
        except RuntimeError as _e:
            return f"RAISED:{_e}"
        finally:
            if _o1 is not None:
                _hc.get_default_hermes_root = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
