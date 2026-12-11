'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='wait_for_auto_thread_info'
    C_FN='cc740_wait_for_auto_thread_info_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _self=_types.SimpleNamespace(_auto_thread_by_chat={},_auto_thread_waiters={},auto_thread_info_for_chat=lambda cid: None)
        _r=_asyncio.run(mod.RelayAdapter.wait_for_auto_thread_info(_self,'chat1',0.01))
        return 'None' if _r is None else str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
