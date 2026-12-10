'''twin for batch181:_is_anthropic_compat_endpoint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_is_anthropic_compat_endpoint'
    C_FN = 'cc181_anthropic_compat_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._ANTHROPIC_COMPAT_PROVIDERS
        mod._ANTHROPIC_COMPAT_PROVIDERS = frozenset(fx.get('providers') or [])
        try:
            return str(mod._is_anthropic_compat_endpoint(fx.get('provider'), fx.get('base_url')))
        finally:
            mod._ANTHROPIC_COMPAT_PROVIDERS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
