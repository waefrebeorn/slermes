'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._start_session_processing'
    C_FN='cc542_start_processing_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        async def _bg(event,session_key): pass
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None,'_process_message_background':lambda self,event,session_key: _bg(event,session_key)})
        _obj=_Sub.__new__(_Sub)
        _obj._active_sessions={}; _obj._session_tasks={}
        _obj._track_session_task=lambda session_key,task: bool(fx.get('track_ok'))
        _cap={}
        _orig_create=_asyncio.create_task
        def _fake_create(coro,name=None):
            _cap['coro']=coro
            class _T:
                def done(self): return False
            return _T()
        _asyncio.create_task=_fake_create
        try: return str(_obj._start_session_processing(object(),'sk'))
        finally:
            _asyncio.create_task=_orig_create
            _c=_cap.get('coro')
            if _c is not None:
                try: _c.close()
                except Exception: pass

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
