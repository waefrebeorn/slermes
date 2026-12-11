'''twin for batch421:_windows_gateway_should_absorb_console_controls.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_windows_gateway_should_absorb_console_controls'
    C_FN = 'cc421_absorb_controls_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'is_windows', None)
        _o2 = getattr(mod, '_gateway_detached_env', None)
        _o3 = getattr(mod, '_stdin_is_tty', None)
        if _o1 is not None:
            mod.is_windows = lambda: bool(fx.get('is_windows'))
        if _o2 is not None:
            mod._gateway_detached_env = lambda: bool(fx.get('detached'))
        if _o3 is not None:
            mod._stdin_is_tty = lambda: bool(fx.get('stdin_tty'))
        try:
            return str(mod._windows_gateway_should_absorb_console_controls())
        finally:
            if _o1 is not None:
                mod.is_windows = _o1
            if _o2 is not None:
                mod._gateway_detached_env = _o2
            if _o3 is not None:
                mod._stdin_is_tty = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
