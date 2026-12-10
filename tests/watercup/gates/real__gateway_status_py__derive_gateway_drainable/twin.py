'''twin for batch379:derive_gateway_drainable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'derive_gateway_drainable'
    C_FN = 'cc379_derive_drainable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_DRAINABLE_GATEWAY_STATES', None)
        if _o1 is not None:
            mod._DRAINABLE_GATEWAY_STATES = frozenset(fx.get('states') or [])
        try:
            return str(mod.derive_gateway_drainable(gateway_running=bool(fx.get('gateway_running')), gateway_state=fx.get('gateway_state')))
        finally:
            if _o1 is not None:
                mod._DRAINABLE_GATEWAY_STATES = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
