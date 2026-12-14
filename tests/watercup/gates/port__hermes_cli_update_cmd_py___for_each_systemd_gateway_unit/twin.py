'''twin for batch440:_for_each_systemd_gateway_unit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_fleet.py'
    PY_FN = '_for_each_systemd_gateway_unit'
    C_FN = 'cc440_for_each_unit_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import subprocess as _sp
        _done = []
        _timed = []
        _o1 = getattr(mod, '_is_hermes_gateway_unit', None)
        if _o1 is not None:
            mod._is_hermes_gateway_unit = lambda u: u in (fx.get('gateway_units') or [])
        def _proc(svc):
            if svc in (fx.get('timeout_units') or []):
                raise _sp.TimeoutExpired('systemctl', 5)
            _done.append(svc)
        def _on_to(svc, exc):
            _timed.append(svc)
        try:
            mod._for_each_systemd_gateway_unit(fx.get('stdout') or '', process_unit=_proc, on_unit_timeout=_on_to)
            return f"{_done}|{_timed}"
        finally:
            if _o1 is not None:
                mod._is_hermes_gateway_unit = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
