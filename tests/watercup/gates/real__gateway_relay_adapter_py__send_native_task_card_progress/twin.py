'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='send_native_task_card_progress'
    C_FN='cc743_send_native_task_card_progress_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _cf(*a,**k): return mod.SendResult(success=True)
        _self=_types.SimpleNamespace(_task_card_metadata=lambda rt,md: {},_card_frame=_cf)
        _r=_asyncio.run(mod.RelayAdapter.send_native_task_card_progress(_self,'chat1',[]))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
