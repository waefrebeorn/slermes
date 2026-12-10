'''twin for batch250:GatewayRuntimeSnapshot.has_process_service_mismatch.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = 'GatewayRuntimeSnapshot.has_process_service_mismatch'
    C_FN = 'cc249_mismatch_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _snap = mod.GatewayRuntimeSnapshot(
            manager=fx.get('manager') or '',
            service_installed=bool(fx.get('service_installed')),
            service_running=bool(fx.get('service_running')),
            gateway_pids=tuple(fx.get('pids') or ()),
            service_scope=fx.get('service_scope'))
        return str(_snap.has_process_service_mismatch)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
