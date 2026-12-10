'''twin for batch379:derive_gateway_busy.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'derive_gateway_busy'
    C_FN = 'cc379_derive_busy_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_DRAINABLE_GATEWAY_STATES', None)
        _o2 = getattr(mod, 'parse_active_agents', None)
        if _o1 is not None:
            mod._DRAINABLE_GATEWAY_STATES = frozenset(fx.get('states') or [])
        if _o2 is not None:
            mod.parse_active_agents = lambda v: int(fx.get('parsed_agents') or 0)
        try:
            return str(mod.derive_gateway_busy(gateway_running=bool(fx.get('gateway_running')), gateway_state=fx.get('gateway_state'), active_agents=0))
        finally:
            if _o1 is not None:
                mod._DRAINABLE_GATEWAY_STATES = _o1
            if _o2 is not None:
                mod.parse_active_agents = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
