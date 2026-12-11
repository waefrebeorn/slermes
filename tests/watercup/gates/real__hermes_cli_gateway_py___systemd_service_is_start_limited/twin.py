'''twin for batch421:_systemd_service_is_start_limited.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_systemd_service_is_start_limited'
    C_FN = 'cc421_start_limited_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_read_systemd_unit_properties', None)
        _o2 = getattr(mod, '_systemd_unit_is_start_limited', None)
        if _o1 is not None:
            mod._read_systemd_unit_properties = lambda system=False: {}
        if _o2 is not None:
            mod._systemd_unit_is_start_limited = lambda props: bool(fx.get('limited'))
        try:
            return str(mod._systemd_service_is_start_limited(False))
        finally:
            if _o1 is not None:
                mod._read_systemd_unit_properties = _o1
            if _o2 is not None:
                mod._systemd_unit_is_start_limited = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
