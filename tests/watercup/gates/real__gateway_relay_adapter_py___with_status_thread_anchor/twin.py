'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='_with_status_thread_anchor'
    C_FN='cc728_with_status_thread_anchor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _json
        _self=_types.SimpleNamespace(_platform_by_chat={},_chat_type_by_chat={},_last_inbound_ts_by_chat={})
        _r=mod.RelayAdapter._with_status_thread_anchor(_self,'chat1',{'a':1})
        return _json.dumps(_r,sort_keys=True)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
