'''twin for batch384:_deep_merge_request_overrides.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/run.py'
    PY_FN = '_deep_merge_request_overrides'
    C_FN = 'cc384_deep_merge_req_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _r = mod._deep_merge_request_overrides(_copy.deepcopy(fx.get('base')), _copy.deepcopy(fx.get('override')))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
