'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._cleanup_finished_session_task'
    C_FN='cc537_cleanup_finished_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _obj=_Sub.__new__(_Sub)
        def _release(session_key,guard=None):
            if not fx.get('still_active'): _obj._active_sessions.pop(session_key,None)
        _obj._release_session_guard=_release
        _obj._active_sessions={'sk':'guard'}; _obj._session_tasks={'sk':'task'}; _obj._requeue_counts={'sk':1}
        _obj._cleanup_finished_session_task('sk',None)
        return f"{'sk' not in _obj._session_tasks}|{'sk' not in _obj._requeue_counts}"

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
