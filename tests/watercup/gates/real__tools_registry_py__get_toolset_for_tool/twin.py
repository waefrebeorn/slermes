'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='get_toolset_for_tool'
    C_FN='cc708_get_toolset_for_tool_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _r=mod.ToolRegistry().get_toolset_for_tool('nope')
        return 'None' if _r is None else str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
