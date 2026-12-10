'''twin for batch314:current_scope_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'current_scope_key'
    C_FN = 'cc314_current_scope_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'hermes_home_key', None)
        if _o1 is not None:
            mod.hermes_home_key = lambda *a, **kw: fx.get('key') or ''
        try:
            _fn = getattr(mod.ToolRegistry, 'current_scope_key', None) or getattr(mod, 'current_scope_key')
            return _fn()
        finally:
            if _o1 is not None:
                mod.hermes_home_key = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
