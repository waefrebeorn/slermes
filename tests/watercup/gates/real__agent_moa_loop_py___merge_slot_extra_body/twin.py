'''twin for batch116:_merge_slot_extra_body.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_merge_slot_extra_body'
    C_FN = 'cc116_merge_slot_extra_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import json as _j
        return _j.dumps(self._mod._merge_slot_extra_body(_copy.deepcopy(fx.get('slot')), _copy.deepcopy(fx.get('caller'))), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
