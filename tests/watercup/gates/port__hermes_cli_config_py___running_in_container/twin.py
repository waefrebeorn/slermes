'''twin for batch409:_running_in_container.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/config.py'
    PY_FN = '_running_in_container'
    C_FN = 'cc409_running_container_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_constants as _hc
        _o1 = getattr(_hc, 'is_container', None)
        if _o1 is not None:
            def _ic():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return bool(fx.get('result'))
            _hc.is_container = _ic
        try:
            return str(mod._running_in_container())
        finally:
            if _o1 is not None:
                _hc.is_container = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
