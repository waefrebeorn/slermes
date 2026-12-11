'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_save_provider_state'
    C_FN='cc756_save_provider_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _rec=[]
        _old=mod.__dict__.get('_store_provider_state')
        mod.__dict__['_store_provider_state']=lambda s,p,st,set_active=True: _rec.append((p,set_active))
        try:
            mod._save_provider_state({},'xai',{'k':1})
            return _rec[0][0]+'|'+str(_rec[0][1])
        finally: mod.__dict__['_store_provider_state']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
