'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='get_curated_nous_model_ids'
    C_FN='cc825_get_curated_nous_model_ids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.model_catalog'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.get_curated_nous_models=lambda: []
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'model_catalog',None); _pkg.model_catalog=_fake
        _g=mod.get_curated_nous_model_ids.__globals__
        _oldpm=_g.get('_PROVIDER_MODELS'); _g['_PROVIDER_MODELS']={}
        try:
            _r=mod.get_curated_nous_model_ids()
            return str(_r)
        finally:
            _g['_PROVIDER_MODELS']=_oldpm
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.model_catalog=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
