'''twin for batch121:_is_relay_wrapped_callback_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = '_is_relay_wrapped_callback_error'
    C_FN = 'cc121_is_relay_wrapped_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        _kind = type(fx.get('cb_name') or 'CbError', (Exception,), {})
        _kind.__module__ = fx.get('cb_module') or 'builtins'
        _cb = _kind(fx.get('cb_msg') or '')
        if fx.get('same'):
            return str(self._mod._is_relay_wrapped_callback_error(_cb, _cb))
        _relay = RuntimeError(fx.get('relay_msg') or '') if fx.get('relay_is_runtime') else ValueError(fx.get('relay_msg') or '')
        return str(self._mod._is_relay_wrapped_callback_error(_relay, _cb))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
