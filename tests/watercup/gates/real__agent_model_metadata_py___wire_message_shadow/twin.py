'''twin for batch94:_wire_message_shadow.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/model_metadata.py'
    PY_FN = '_wire_message_shadow'
    C_FN = 'mm94_wire_shadow_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o = mod.unpriced_replay_fields
        mod.unpriced_replay_fields = lambda: set(fx.get('unpriced') or [])
        import copy as _copy
        import json as _j
        try:
            _r = mod._wire_message_shadow(_copy.deepcopy(fx.get('msg') or {}))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod.unpriced_replay_fields = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
