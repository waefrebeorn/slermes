'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_run_in_task'
    C_FN='cc944_run_in_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        class _Ctx:
            def copy(self): return self
            def run(self,fn,cb,*a,**k): return fn(cb,*a,**k)
        _self=_types.SimpleNamespace(_with_scope_stack=lambda cb,*a,**k: cb(*a,**k))
        _task=_types.SimpleNamespace(context=_Ctx())
        _r=mod._Runtime._run_in_task(_self,_task,lambda: 'cb1')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
