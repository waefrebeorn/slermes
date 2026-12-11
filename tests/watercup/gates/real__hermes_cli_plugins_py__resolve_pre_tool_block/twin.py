'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='resolve_pre_tool_block'
    C_FN='cc845_resolve_pre_tool_block_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.resolve_pre_tool_block.__globals__
        _old=_g.get('_dispatch_pre_tool_call_hooks'); _g['_dispatch_pre_tool_call_hooks']=lambda *a,**k: (None,None)
        try:
            _r=mod.resolve_pre_tool_block('t1',{})
            return 'None' if _r is None else str(_r)
        finally: _g['_dispatch_pre_tool_call_hooks']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
