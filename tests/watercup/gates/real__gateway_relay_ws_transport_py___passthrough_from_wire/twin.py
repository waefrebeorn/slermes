'''twin for gateway/relay/ws_transport.py:_passthrough_from_wire.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = '_passthrough_from_wire'
    C_FN = 'wt82_passthrough_from_wire_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        pf = mod._passthrough_from_wire(_copy.deepcopy(fx.get('raw') or {}))
        return "|".join([pf.platform, pf.bot_id, pf.method, pf.path,
                         _j.dumps([list(h) for h in pf.headers]), pf.body.hex(), str(pf.profile)])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
