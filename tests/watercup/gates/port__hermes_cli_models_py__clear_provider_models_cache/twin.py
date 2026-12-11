'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='clear_provider_models_cache'
    C_FN='cc818_clear_provider_models_cache_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fakes={}
        _mc=_types.ModuleType('hermes_cli.model_catalog'); _mc.clear_fetch_backoff=lambda: None; _fakes['hermes_cli.model_catalog']=_mc
        _pr=_types.ModuleType('providers'); _pr.list_providers=lambda: []; _fakes['providers']=_pr
        _lk=_types.ModuleType('hermes_cli.models_cache_lock'); _lk.write_under_cache_lock=lambda fn: fn(); _fakes['hermes_cli.models_cache_lock']=_lk
        _olds={}
        for _k,_v in _fakes.items():
            _olds[_k]=_sys.modules.get(_k); _sys.modules[_k]=_v
            _parent=_sys.modules.get(_k.rsplit('.',1)[0]) if '.' in _k else None
            if _parent is not None:
                _olds[_k+'@attr']=getattr(_parent,_k.rsplit('.',1)[1],None); setattr(_parent,_k.rsplit('.',1)[1],_v)
        _g=mod.clear_provider_models_cache.__globals__
        _oldp=_g.get('_provider_models_cache_path'); _g['_provider_models_cache_path']=lambda: _pl.Path('C:/nonexistent-b818-cache.json')
        try:
            mod.clear_provider_models_cache()
            return 'done'
        finally:
            _g['_provider_models_cache_path']=_oldp
            for _k in list(_fakes.keys()):
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
                _parent=_sys.modules.get(_k.rsplit('.',1)[0]) if '.' in _k else None
                if _parent is not None: setattr(_parent,_k.rsplit('.',1)[1],_olds[_k+'@attr'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
