'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_dispatch_pre_tool_call_hooks'
    C_FN='cc832_dispatch_pre_tool_call_hooks_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._dispatch_pre_tool_call_hooks.__globals__
        _olds={}
        for _k,_v in [('_get_pre_tool_call_directive_details',lambda *a,**k: _types.SimpleNamespace(modified_args=None)),('_resolve_block_from_details',lambda *a,**k: None)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._dispatch_pre_tool_call_hooks('t1',{})
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
