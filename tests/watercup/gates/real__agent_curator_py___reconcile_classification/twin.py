'''twin for batch219:_reconcile_classification.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_reconcile_classification'
    C_FN = 'cc219_reconcile_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _r = mod._reconcile_classification(
            list(fx.get('removed') or []),
            _copy.deepcopy(fx.get('heuristic') or {}),
            _copy.deepcopy(fx.get('model_block') or {}),
            set(fx.get('destinations') or []),
            absorbed_declarations=_copy.deepcopy(fx.get('absorbed')))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
