'''twin for batch87:_is_dual_surface_anthropic_host.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_openai_url.py'
    PY_FN = '_is_dual_surface_anthropic_host'
    C_FN = 'ax87_dual_surface_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return str(self._mod._is_dual_surface_anthropic_host(fx.get('url') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
