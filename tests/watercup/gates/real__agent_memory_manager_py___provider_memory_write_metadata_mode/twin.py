'''twin for batch126:_provider_memory_write_metadata_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = '_provider_memory_write_metadata_mode'
    C_FN = 'cc126_metadata_mode_json'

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
        import types as _types
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_provider_memory_write_metadata_mode'):
                _cls = _c
                break
        _obj = object.__new__(_cls)
        _prov = _types.SimpleNamespace(on_memory_write=lambda *a, **k: None)
        try:
            return _obj._provider_memory_write_metadata_mode(_prov)
        finally:
            mod._signature_params = _o1
            mod._has_var_kwargs = _o2


    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
