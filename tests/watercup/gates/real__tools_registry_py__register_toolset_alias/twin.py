'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='register_toolset_alias'
    C_FN='cc718_register_toolset_alias_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _r=mod.ToolRegistry(); _r.register_toolset_alias('alias1','ts1')
        return str(_r.get_registered_toolset_aliases())

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
