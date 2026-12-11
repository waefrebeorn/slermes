'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='list_available_providers'
    C_FN='cc826_list_available_providers_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.models_catalog_static'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.listed_canonical_providers=lambda: []
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'models_catalog_static',None); _pkg.models_catalog_static=_fake
        _g=mod.list_available_providers.__globals__
        _olds={}
        for _k,_v in [('_PROVIDER_ALIASES',{}),('_PROVIDER_LABELS',{}),('_provider_has_credentials',lambda pid: False)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod.list_available_providers()
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.models_catalog_static=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
