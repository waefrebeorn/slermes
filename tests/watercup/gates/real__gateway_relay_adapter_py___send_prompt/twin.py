'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='_send_prompt'
    C_FN='cc735_send_prompt_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _gated(*a,**k): return None
        _self=_types.SimpleNamespace(_resolve_reply_to_for_send=lambda cid,rt,md: None,_with_scope=lambda cid,md: {},_gated_op=_gated)
        _r=_asyncio.run(mod.RelayAdapter._send_prompt(_self,'chat1',prompt_kind='clarify',text='hi',prompt_id='p1',options=[]))
        return 'None' if _r is None else str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
