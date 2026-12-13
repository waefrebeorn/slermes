'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/tool_executor.py'
    PY_FN='_emit_terminal_post_tool_call'
    C_FN='cc1939_emit_terminal_post_tool_call_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _self=_types.SimpleNamespace()
        try:
            _r=mod._emit_terminal_post_tool_call('bash -c "echo hi"', function_name='bash -c "echo hi"', function_args={}, result={}, effective_task_id='bash -c "echo hi"', tool_call_id=None)
            return str(_r)
        except BaseException as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
