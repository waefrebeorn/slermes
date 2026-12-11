'''twin for batch415:_detect_light_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = '_detect_light_mode'
    C_FN = 'cc415_detect_light_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_LIGHT_MODE_CACHE', None)
        _o2 = getattr(mod, '_detect_light_mode_uncached', None)
        if _o1 is not None:
            mod._LIGHT_MODE_CACHE = fx.get('cache')
        if _o2 is not None:
            def _uncached():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return bool(fx.get('uncached'))
            mod._detect_light_mode_uncached = _uncached
        try:
            return str(mod._detect_light_mode())
        finally:
            if _o1 is not None:
                mod._LIGHT_MODE_CACHE = _o1
            if _o2 is not None:
                mod._detect_light_mode_uncached = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
