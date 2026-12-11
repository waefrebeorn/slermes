'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='get_all_tool_names'
    C_FN='cc451_get_all_tool_names_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _reg=mod.ToolRegistry.__new__(mod.ToolRegistry)
        _o1=getattr(mod.ToolRegistry,'_snapshot_entries',None)
        if _o1 is not None: mod.ToolRegistry._snapshot_entries=lambda self: [_types.SimpleNamespace(name=n) for n in (fx.get('names') or [])]
        try: return str(_reg.get_all_tool_names())
        finally:
            if _o1 is not None: mod.ToolRegistry._snapshot_entries=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
