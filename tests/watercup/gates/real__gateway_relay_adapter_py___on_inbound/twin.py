'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='_on_inbound'
    C_FN='cc735_on_inbound_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _noop(*a,**k): return None
        async def _coro_false(*a,**k): return False
        _ev=_types.SimpleNamespace(source=_types.SimpleNamespace(),get_command=lambda: 'x')
        _self=_types.SimpleNamespace(_message_handler=None,_inbound_dedupe_key=lambda e: None,_seen_inbound={},_capture_ingress_scope=lambda e: None,_remember_discord_labels=_noop,_stamp_slack_session_thread=lambda e: None,_consume_prompt_response=lambda e: _coro_false(),_localize_inbound_media=_noop,handle_message=_noop)
        _old=mod.__dict__.get('note_delivered')
        mod.__dict__['note_delivered']=lambda s: None
        try:
            _asyncio.run(mod.RelayAdapter._on_inbound(_self,_ev))
            return 'done'
        finally: mod.__dict__['note_delivered']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
