'''twin for batch390:_plugin_override_allowed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_plugin_override_allowed'
    C_FN = 'cc390_override_allowed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _self = mod.ToolRegistry.__new__(mod.ToolRegistry)
        _self._plugin_override_policy = {(p[0] if p[0] else None, p[1]): _types.SimpleNamespace(allowed=bool(p[2])) for p in (fx.get('policies') or [])}
        return str(_self._plugin_override_allowed(fx.get('scope'), fx.get('ns') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
