'''twin for batch395:has_middleware.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'has_middleware'
    C_FN = 'cc395_has_middleware_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, '_delivery_manager', None)
        if _o1 is not None:
            if fx.get('has_method'):
                _mgr = _types.SimpleNamespace(has_middleware=lambda kind: bool(fx.get('method_result')), _middleware=dict(fx.get('middleware') or {}))
            else:
                _mgr = _types.SimpleNamespace(_middleware=dict(fx.get('middleware') or {}))
            mod._delivery_manager = lambda: _mgr
        try:
            return str(mod.has_middleware(fx.get('kind') or ''))
        finally:
            if _o1 is not None:
                mod._delivery_manager = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
