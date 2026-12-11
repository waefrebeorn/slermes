'''twin for batch400:_systemd_watchdog_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_systemd_watchdog_seconds'
    C_FN = 'cc400_watchdog_seconds_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, 'load_gateway_config', None)
        _o2 = getattr(mod, 'coerce_systemd_watchdog_seconds', None)
        if _o1 is not None:
            def _load():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return _types.SimpleNamespace(systemd_watchdog_seconds=0)
            mod.load_gateway_config = _load
        if _o2 is not None:
            mod.coerce_systemd_watchdog_seconds = lambda v: int(fx.get('coerced') or 0)
        try:
            return str(mod._systemd_watchdog_seconds())
        finally:
            if _o1 is not None:
                mod.load_gateway_config = _o1
            if _o2 is not None:
                mod.coerce_systemd_watchdog_seconds = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
