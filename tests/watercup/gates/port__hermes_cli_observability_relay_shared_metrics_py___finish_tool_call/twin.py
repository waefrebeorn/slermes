'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_finish_tool_call'
    C_FN='cc949_finish_tool_call_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_guarded=lambda *a,**k: None,_event_metadata=lambda: {},_run_in_task=lambda *a,**k: None,relay=_types.SimpleNamespace(tools=_types.SimpleNamespace(call_end='ce'),ToolExecutionResult=lambda f: f))
        _tc=_types.SimpleNamespace(category='c1',approval_outcome='o1',started_ns=0,tool_name='t1',handle='h1')
        _r=mod._Runtime._finish_tool_call(_self,object(),_tc,{})
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
