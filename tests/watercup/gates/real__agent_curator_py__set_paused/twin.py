'''twin for batch217:set_paused.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'set_paused'
    C_FN = 'cc217_set_paused_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod.load_state
        _o2 = mod.save_state
        _saved = {}
        mod.load_state = lambda: _copy.deepcopy(fx.get('state') or {})
        mod.save_state = lambda data: _saved.update(data)
        try:
            mod.set_paused(bool(fx.get('paused')))
            return _j.dumps(_saved, sort_keys=True)
        finally:
            mod.load_state = _o1
            mod.save_state = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
