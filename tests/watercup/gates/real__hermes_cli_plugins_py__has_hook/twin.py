'''twin for batch395:has_hook.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'has_hook'
    C_FN = 'cc395_has_hook_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, '_delivery_manager', None)
        if _o1 is not None:
            mod._delivery_manager = lambda: _types.SimpleNamespace(has_hook=lambda name: bool(fx.get('result')))
        try:
            return str(mod.has_hook(fx.get('hook_name') or ''))
        finally:
            if _o1 is not None:
                mod._delivery_manager = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
