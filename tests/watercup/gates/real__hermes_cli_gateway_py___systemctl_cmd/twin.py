'''twin for batch400:_systemctl_cmd.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_systemctl_cmd'
    C_FN = 'cc400_systemctl_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, '_ensure_user_systemd_env', None)
        if _o1 is not None:
            mod._ensure_user_systemd_env = lambda: None
        try:
            return _j.dumps(mod._systemctl_cmd(bool(fx.get('system'))))
        finally:
            if _o1 is not None:
                mod._ensure_user_systemd_env = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
