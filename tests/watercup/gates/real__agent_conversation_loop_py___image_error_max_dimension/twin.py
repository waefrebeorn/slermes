'''twin for batch149:_image_error_max_dimension.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/turn_recovery.py'
    PY_FN = '_image_error_max_dimension'
    C_FN = 'cc149_image_max_dimension_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _exc = Exception(fx.get('error') or '')
        _exc.message = fx.get('message')
        _exc.body = fx.get('body')
        _r = mod._image_error_max_dimension(_exc)
        return str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
