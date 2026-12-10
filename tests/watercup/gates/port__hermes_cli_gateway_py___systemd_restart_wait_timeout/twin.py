'''twin for hermes_cli/gateway.py:_systemd_restart_wait_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_systemd_restart_wait_timeout'
    C_FN = 'gw75_systemd_wait_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o = mod._read_systemd_unit_properties
        mod._read_systemd_unit_properties = lambda system=False, properties=(): _copy.deepcopy(fx.get('props') or {})
        try:
            return mod._systemd_restart_wait_timeout(bool(fx.get('system')))
        finally:
            mod._read_systemd_unit_properties = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
