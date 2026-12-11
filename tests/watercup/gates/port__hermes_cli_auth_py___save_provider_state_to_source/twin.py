'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_save_provider_state_to_source'
    C_FN='cc758_save_provider_state_to_source_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _rec=[]
        _olds={}
        for _k,_v in [('_store_provider_state',lambda s,p,st,set_active=True: _rec.append((p,set_active))),('_save_auth_store',lambda s: _rec.append('saved'))]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        try:
            mod._save_provider_state_to_source({},'xai',{'k':1},None)
            return _rec[0][0]+'|'+str(_rec[0][1])+'|'+_rec[1]
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
