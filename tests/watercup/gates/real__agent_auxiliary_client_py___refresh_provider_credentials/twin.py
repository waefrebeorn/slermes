'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_refresh_provider_credentials'
    C_FN='cc866_refresh_provider_credentials_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='providers'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.get_provider_profile=lambda name: None
        _sys.modules[_key]=_fake
        _g=mod._refresh_provider_credentials.__globals__
        _olds={}
        for _k,_v in [('_normalize_aux_provider',lambda p: 'zzz'),('_CREDENTIAL_REFRESHERS',{})]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._refresh_provider_credentials('zzz')
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
