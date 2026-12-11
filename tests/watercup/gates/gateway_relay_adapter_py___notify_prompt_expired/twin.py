'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter._notify_prompt_expired'
    C_FN='cc528_notify_expired_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio, types as _types
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _cap={'ack':False}
        _obj._send_lifecycle_ack=lambda *a,**kw: _cap.update(ack=True)
        _obj._prompt_reply_metadata=lambda event: {}
        _o1=getattr(mod,'t',None)
        if _o1 is not None: mod.t=lambda key: 'expired-msg'
        _ev=_types.SimpleNamespace(source=_types.SimpleNamespace(chat_id=fx.get('chat_id')))
        try:
            _asyncio.run(_obj._notify_prompt_expired(_ev))
            return str(_cap['ack'])
        finally:
            if _o1 is not None: mod.t=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
