'''twin for batch59:WebSocketRelayTransport.auth_revoked.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = 'WebSocketRelayTransport.auth_revoked'
    C_FN = 'gz59_auth_revoked_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        obj = mod.WebSocketRelayTransport.__new__(mod.WebSocketRelayTransport)
        obj._auth_revoked = bool(fx.get('revoked'))
        return obj.auth_revoked

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
