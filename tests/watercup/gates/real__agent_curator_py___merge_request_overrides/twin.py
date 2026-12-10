'''twin for batch218:_merge_request_overrides.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_merge_request_overrides'
    C_FN = 'cc218_merge_overrides_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        return _j.dumps(mod._merge_request_overrides(_copy.deepcopy(fx.get('runtime')),
                                                     _copy.deepcopy(fx.get('slot'))), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
