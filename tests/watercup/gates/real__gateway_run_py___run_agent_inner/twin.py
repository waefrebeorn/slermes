'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_turn.py'
    PY_FN='GatewayRunner._run_agent_inner'
    C_FN='cc1034_run_agent_inner_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _sc(h): return None
        async def _tr(c): return None
        async def _im(c,e): return None
        async def _cl(*a,**k): return None
        async def _aw(*a,**k): return 'done1'
        async def _fz(*a,**k): return None
        async def _dp(*a,**k): return (None,None)
        async def _mk(*a,**k): return None
        _trr=_types.SimpleNamespace(run_sync=lambda *a,**k: 'done1')
        _ctx=_types.SimpleNamespace(mute_notification_reply=True,stream_consumer_holder=[],result_holder=['done1'],run_generation=1,_cleanup_adapter=None,_cleanup_msg_ids=[],session_key='sk1',_cleanup_progress=False)
        _self=_types.SimpleNamespace(_get_proxy_url=lambda: None,_run_agent_display_settings=lambda s: _types.SimpleNamespace(_native_slack_task_cards=None,needs_progress_queue=False,log_mode_enabled=False),_run_agent_build_turn_context=lambda *a,**k: (_ctx,_trr,None),_run_agent_bind_turn_wiring=lambda *a,**k: None,_run_agent_stream_consumer_task=_sc,_run_agent_track_agent=_tr,_run_agent_monitor_for_interrupt=_im,_run_agent_cleanup_turn_tasks=_cl,_run_agent_start_turn_worker=lambda c,f: _types.SimpleNamespace(executor_task=None),_run_agent_await_turn_worker=_aw,_run_agent_evict_on_fallback=lambda c: None,_delivery_adapter_for=lambda s: None,_run_agent_finalize_streaming_tts=_fz,_run_agent_drain_pending=_dp,_run_agent_mark_streamed_delivery=_mk)
        _src=_types.SimpleNamespace(platform=_types.SimpleNamespace(value='cli'),user_id='u1',chat_id='c1',chat_type='dm',thread_id=None)
        _r=_aio.run(mod.GatewayRunner._run_agent_inner(_self,'hello','',[],_src,'sid1'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
