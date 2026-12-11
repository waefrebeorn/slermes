'''twin for batch404:_pricing_profile_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_pricing_profile_key'
    C_FN = 'cc404_pricing_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_constants as _hc
        _o1 = getattr(_hc, 'hermes_home_key', None)
        if _o1 is not None:
            _hc.hermes_home_key = lambda *a, **kw: fx.get('key') or ''
        try:
            return mod._pricing_profile_key()
        finally:
            if _o1 is not None:
                _hc.hermes_home_key = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
