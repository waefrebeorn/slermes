'''twin for batch386:supports_pre_compress_checkpoint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = 'supports_pre_compress_checkpoint'
    C_FN = 'cc386_supports_checkpoint_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        class _Sub(mod.MemoryManager):
            pass
        _self = _Sub.__new__(_Sub)
        _versions = list(fx.get('versions') or [])
        _provs = [_types.SimpleNamespace(name=f'p{i}') for i in range(len(_versions))]
        _self._providers = _provs
        _orig = getattr(mod.MemoryManager, '_checkpoint_api_version', None)
        _Sub._checkpoint_api_version = lambda self, p: _versions[_provs.index(p)]
        try:
            return str(_self.supports_pre_compress_checkpoint(int(fx.get('api_version') or 0)))
        finally:
            pass

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
