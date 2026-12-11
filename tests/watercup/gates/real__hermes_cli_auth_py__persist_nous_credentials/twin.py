'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='persist_nous_credentials'
    C_FN='cc765_persist_nous_credentials_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _olds={}
        for _k,_v in [('_save_active_provider_state',lambda *a,**k: None),('_write_shared_nous_state',lambda *a,**k: None)]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        _key='agent.credential_pool'; _oldm=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.load_pool=lambda pid: _types.SimpleNamespace(entries=lambda: [])
        _sys.modules[_key]=_fake
        try:
            _r=mod.persist_nous_credentials({'access_token':'t'})
            return 'None' if _r is None else str(_r)
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]
            if _oldm is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_oldm

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
