'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='_seal_open_draft'
    C_FN='cc734_seal_open_draft_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _self=_types.SimpleNamespace(_draft_key=lambda cid,md: 'dk',_open_draft_by_chat={'dk':'d1'},_sealed_draft_by_chat={},_evict_oldest=lambda d: None,_transport=None)
        _r=_asyncio.run(mod.RelayAdapter._seal_open_draft(_self,'chat1','hi',None))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
