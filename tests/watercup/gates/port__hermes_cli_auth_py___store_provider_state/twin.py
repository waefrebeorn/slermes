'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_store_provider_state'
    C_FN='cc756_store_provider_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _json
        _olds={}
        for _k,_v in [('note_store_write',lambda s,p,st: None),('_store_section',lambda s,k: {})]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        _store={'providers':{}}
        try:
            mod._store_provider_state(_store,'xai',{'k':1})
            return _json.dumps(_store)
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
