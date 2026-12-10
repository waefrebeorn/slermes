'''twin for gateway/relay/ws_transport.py:_disconnect_drain_grace_s.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = '_disconnect_drain_grace_s'
    C_FN = 'wt80_disconnect_drain_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o = mod._env_disconnect_budget_s
        mod._env_disconnect_budget_s = lambda: float(fx.get('env_budget') or 0.0)
        try:
            return repr(mod._disconnect_drain_grace_s(fx.get('budget_s')))
        finally:
            mod._env_disconnect_budget_s = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
