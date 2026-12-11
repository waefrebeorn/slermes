'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_open_tool_call'
    C_FN='cc948_open_tool_call_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_run_in_task=lambda task,fn,*a,**k: 'hdl',relay=_types.SimpleNamespace(tools=_types.SimpleNamespace(call='tc')),_event_metadata=lambda: {})
        _task=_types.SimpleNamespace(handle='th')
        _r=mod._Runtime._open_tool_call(_self,_task,{})
        return str(_r.handle)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
