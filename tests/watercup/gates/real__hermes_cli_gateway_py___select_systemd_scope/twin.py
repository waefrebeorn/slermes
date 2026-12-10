'''twin for batch364:_select_systemd_scope.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_select_systemd_scope'
    C_FN = 'cc364_select_scope_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _P:
            def __init__(self, exists):
                self._exists = exists
            def exists(self):
                return self._exists
        _o1 = getattr(mod, 'get_systemd_unit_path', None)
        if _o1 is not None:
            mod.get_systemd_unit_path = lambda system=False: _P(bool(fx.get('sys_exists') if system else fx.get('user_exists')))
        try:
            return str(mod._select_systemd_scope(bool(fx.get('system_arg'))))
        finally:
            if _o1 is not None:
                mod.get_systemd_unit_path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
