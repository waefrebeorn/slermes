'''twin for gateway/relay/ws_transport.py:WebSocketRelayTransport._bot_id_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = 'WebSocketRelayTransport._bot_id_for'
    C_FN = 'wt81_bot_id_for_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = mod.WebSocketRelayTransport
        _T = type('T81', (_cls,), {m: (lambda *a, **k: None) for m in getattr(_cls, '__abstractmethods__', ())})
        obj = object.__new__(_T)
        obj._identities = [(p, b) for p, b in fx.get('identities') or []]
        return obj._bot_id_for(fx.get('platform'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
