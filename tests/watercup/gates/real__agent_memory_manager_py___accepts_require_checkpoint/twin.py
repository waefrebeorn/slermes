'''twin for batch126:_accepts_require_checkpoint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = '_accepts_require_checkpoint'
    C_FN = 'cc126_accepts_require_checkpoint_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import inspect as _inspect
        def _mk_params():
            if fx.get('params') is None:
                return None
            return {k: _types.SimpleNamespace(kind=getattr(_inspect.Parameter, v)) for k, v in (fx.get('params') or {}).items()}
        _o1 = mod._signature_params
        _o2 = mod._has_var_kwargs
        mod._signature_params = lambda fn: _mk_params()
        mod._has_var_kwargs = lambda params: bool(fx.get('has_var_kwargs'))
        try:
            return str(mod._accepts_require_checkpoint(lambda *a, **k: None))
        finally:
            mod._signature_params = _o1
            mod._has_var_kwargs = _o2


    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
