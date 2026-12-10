'''twin for gateway/relay/ws_transport.py:_ws_dial_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = '_ws_dial_url'
    C_FN = 'wt80_ws_dial_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return self._mod._ws_dial_url(fx.get('url'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
