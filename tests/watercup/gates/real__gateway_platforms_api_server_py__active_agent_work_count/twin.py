'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='active_agent_work_count'
    C_FN='cc454_active_work_count_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _self._pending_agent_requests=int(fx.get('pending') or 0)
        _self._inflight_agent_runs=int(fx.get('inflight') or 0)
        _self._active_run_tasks={str(i): _types.SimpleNamespace(done=(lambda d: (lambda: d))(bool(x))) for i,x in enumerate(fx.get('tasks_done') or [])}
        return str(_self.active_agent_work_count())

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
