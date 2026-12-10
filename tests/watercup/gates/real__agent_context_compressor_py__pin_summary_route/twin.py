'''twin for batch348:pin_summary_route.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'pin_summary_route'
    C_FN = 'cc348_pin_route_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _var = getattr(mod, '_SUMMARY_ROUTE_PIN', None)
        _tok = _var.set(_copy.deepcopy(fx.get('prior'))) if _var is not None else None
        try:
            with mod.pin_summary_route(_copy.deepcopy(fx.get('route'))):
                _inside = _var.get() if _var is not None else None
            _after = _var.get() if _var is not None else None
            return f"{_j.dumps(_inside, sort_keys=True) if _inside is not None else 'None'}|{_j.dumps(_after, sort_keys=True) if _after is not None else 'None'}"
        finally:
            if _var is not None:
                _var.reset(_tok)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
