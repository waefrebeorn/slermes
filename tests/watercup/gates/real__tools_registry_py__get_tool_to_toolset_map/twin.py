'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='get_tool_to_toolset_map'
    C_FN='cc479_tool_to_toolset_map_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _j
        _reg=mod.ToolRegistry.__new__(mod.ToolRegistry)
        _o1=getattr(mod.ToolRegistry,'_snapshot_entries',None)
        if _o1 is not None: mod.ToolRegistry._snapshot_entries=lambda self: [_types.SimpleNamespace(name=e[0],toolset=e[1]) for e in (fx.get('entries') or [])]
        try: return _j.dumps(_reg.get_tool_to_toolset_map(),sort_keys=True)
        finally:
            if _o1 is not None: mod.ToolRegistry._snapshot_entries=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
