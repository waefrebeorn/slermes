'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='get_registered_toolset_names'
    C_FN='cc479_registered_toolsets_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _reg=mod.ToolRegistry.__new__(mod.ToolRegistry)
        _o1=getattr(mod.ToolRegistry,'_snapshot_entries',None)
        _o2=getattr(mod.ToolRegistry,'_grouped',None)
        if _o1 is not None: mod.ToolRegistry._snapshot_entries=lambda self: []
        if _o2 is not None: mod.ToolRegistry._grouped=staticmethod(lambda entries: {k: [] for k in (fx.get('toolsets') or [])})
        try: return str(_reg.get_registered_toolset_names())
        finally:
            if _o1 is not None: mod.ToolRegistry._snapshot_entries=_o1
            if _o2 is not None: mod.ToolRegistry._grouped=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
