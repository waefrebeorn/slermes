'''twin for batch182:_is_structured_output_rejection.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_is_structured_output_rejection'
    C_FN = 'cc182_structured_rejection_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod.UNSUPPORTED_PARAM_MARKERS
        mod.UNSUPPORTED_PARAM_MARKERS = tuple(fx.get('markers') or [])
        _exc = Exception(fx.get('exc_str') or '')
        _exc.status_code = fx.get('status')
        try:
            return str(mod._is_structured_output_rejection(_exc))
        finally:
            mod.UNSUPPORTED_PARAM_MARKERS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
