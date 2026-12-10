'''twin for batch366:_hermes_version.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_hermes_version'
    C_FN = 'cc366_hermes_version_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.version_info as _vi
        import types as _types
        _o1 = getattr(_vi, 'get_version_info', None)
        if _o1 is not None:
            _vi.get_version_info = lambda: _types.SimpleNamespace(base_version=fx.get('version') or '')
        try:
            return mod._hermes_version()
        finally:
            if _o1 is not None:
                _vi.get_version_info = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
