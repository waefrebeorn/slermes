'''twin for batch383:_is_curator_managed_record.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_usage.py'
    PY_FN = '_is_curator_managed_record'
    C_FN = 'cc383_is_curator_managed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        return str(mod._is_curator_managed_record(_copy.deepcopy(fx.get('record'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
