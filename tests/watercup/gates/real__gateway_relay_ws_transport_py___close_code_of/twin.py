'''twin for gateway/relay/ws_transport.py:WebSocketRelayTransport._close_code_of.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = 'WebSocketRelayTransport._close_code_of'
    C_FN = 'wt81_close_code_of_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        def _frame(c):
            return None if c is None else _NS(code=c)
        _exc = _NS(rcvd=_frame(fx.get('rcvd_code')), sent=_frame(fx.get('sent_code')), code=fx.get('code'))
        return mod.WebSocketRelayTransport._close_code_of(_exc)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
