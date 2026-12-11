'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_create_with_progress_once'
    C_FN='cc854_create_with_progress_once_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._create_with_progress_once.__globals__
        _olds={}
        for _k,_v in [('bypass_chat_sdk_request_transform',lambda kw,c: kw),('_notify_aux_dispatch',lambda *a,**k: None)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        _c=_types.SimpleNamespace(chat=_types.SimpleNamespace(completions=_types.SimpleNamespace(create=lambda **k: 'resp1')))
        try:
            _r=mod._create_with_progress_once(_c,{'model':'m'})
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
