'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_end_pending_tool_calls'
    C_FN='cc949_end_pending_tool_calls_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_finish_tool_call=lambda *a,**k: None)
        _sess=_types.SimpleNamespace(tool_calls={})
        _task=_types.SimpleNamespace(task_id='t1')
        _r=mod._Runtime._end_pending_tool_calls(_self,_sess,_task,{})
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
