'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_fetch_anthropic_models'
    C_FN='cc817_fetch_anthropic_models_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _olds={}
        _specs=[('agent.anthropic_credentials',{'_is_oauth_token':lambda t: False}),('hermes_cli.config',{'get_custom_provider_extra_headers':lambda *a,**k: {}}),('hermes_cli.runtime_provider',{'anthropic_discovery_token':lambda api_key,base_url: None})]
        for _k,_attrs in _specs:
            _olds[_k]=_sys.modules.get(_k)
            _fake=_types.ModuleType(_k); _fake.__dict__.update(_olds[_k].__dict__ if _olds[_k] is not None else {})
            for _an,_av in _attrs.items(): setattr(_fake,_an,_av)
            _sys.modules[_k]=_fake
            _parent=_sys.modules.get(_k.rsplit('.',1)[0])
            if _parent is not None:
                _olds[_k+'@attr']=getattr(_parent,_k.rsplit('.',1)[1],None); setattr(_parent,_k.rsplit('.',1)[1],_fake)
        try:
            _r=mod._fetch_anthropic_models()
            return 'None' if _r is None else str(_r)
        finally:
            for _k in list(_olds.keys()):
                if _k.endswith('@attr'): continue
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
                _parent=_sys.modules.get(_k.rsplit('.',1)[0])
                if _parent is not None: setattr(_parent,_k.rsplit('.',1)[1],_olds[_k+'@attr'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
