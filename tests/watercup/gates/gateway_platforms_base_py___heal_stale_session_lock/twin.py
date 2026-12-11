'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._heal_stale_session_lock'
    C_FN='cc541_heal_stale_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _obj=_Sub.__new__(_Sub)
        _obj.platform=_types.SimpleNamespace(value='test'); _obj._active_sessions={'sk':'guard'} if fx.get('has_guard') else {}
        _obj._pending_messages={'sk':1}; _obj._requeue_counts={'sk':1}; _obj._session_tasks={'sk':1}
        _obj._session_task_is_stale=lambda k: bool(fx.get('stale'))
        _obj._discard_text_debounce=lambda k: None
        _fake=_types.ModuleType('gateway.platforms.base_session_command'); _fake.command_in_flight=lambda guard: bool(fx.get('in_flight'))
        _saved=_sys.modules.get('gateway.platforms.base_session_command'); _sys.modules['gateway.platforms.base_session_command']=_fake
        try: return str(_obj._heal_stale_session_lock('sk'))
        finally:
            if _saved is None: _sys.modules.pop('gateway.platforms.base_session_command',None)
            else: _sys.modules['gateway.platforms.base_session_command']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
