'''twin for hermes_cli/gateway.py:is_linux.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = 'is_linux'
    C_FN = 'gw75_is_linux_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sys as _sys
        _op = _sys.platform
        _sys.platform = fx.get('platform') or ''
        try:
            return self._mod.is_linux()
        finally:
            _sys.platform = _op

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
