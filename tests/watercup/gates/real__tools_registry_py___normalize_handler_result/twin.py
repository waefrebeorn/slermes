'''twin for batch314:_normalize_handler_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_normalize_handler_result'
    C_FN = 'cc314_normalize_result_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _fn = getattr(mod.ToolRegistry, '_normalize_handler_result', None) or getattr(mod, '_normalize_handler_result')
        _r = _fn(fx.get('name') or '', _copy.deepcopy(fx.get('result')))
        return _r if isinstance(_r, str) else _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
