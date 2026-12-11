'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='get_pre_tool_call_directive'
    C_FN='cc845_get_pre_tool_call_directive_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.get_pre_tool_call_directive.__globals__
        _old=_g.get('_get_pre_tool_call_directive_details'); _g['_get_pre_tool_call_directive_details']=lambda *a,**k: _types.SimpleNamespace(action=None,message=None)
        try:
            _r=mod.get_pre_tool_call_directive('t1',{})
            return str(_r)
        finally: _g['_get_pre_tool_call_directive_details']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
