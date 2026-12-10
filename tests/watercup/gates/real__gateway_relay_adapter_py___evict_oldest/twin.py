'''twin for batch261:_evict_oldest.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = '_evict_oldest'
    C_FN = 'cc261_evict_oldest_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _d = {k: 1 for k in (fx.get('entries') or [])}
        mod.RelayAdapter._evict_oldest(_d, fx.get('cap'))
        return _j.dumps(list(_d.keys()), sort_keys=True) if False else _j.dumps(list(_d.keys()))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
