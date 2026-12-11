'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_provider_state_transaction'
    C_FN='cc752_provider_state_transaction_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _cl
        _olds={}
        for _k,_v in [('_auth_store_lock',lambda *a,**k: _cl.nullcontext()),('_load_auth_store',lambda *a,**k: {}),('_load_provider_state_with_source',lambda s,p: (None,None))]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        try:
            with mod._provider_state_transaction('xai') as _triple:
                return str(_triple[0])+'|'+str(_triple[1])+'|'+('None' if _triple[2] is None else str(_triple[2]))
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
