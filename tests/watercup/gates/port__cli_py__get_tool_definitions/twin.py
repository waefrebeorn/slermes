'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='get_tool_definitions'
    C_FN='cc789_get_tool_definitions_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _defs={'hermes_cli.mcp_startup':{'wait_for_mcp_discovery':lambda: None},'tools.schemas':{'get_tool_definitions':lambda *a,**k: []}}
        _olds={}
        for _k,_attrs in _defs.items():
            _olds[_k]=_sys.modules.get(_k)
            _fake=_types.ModuleType(_k); _fake.__dict__.update(_olds[_k].__dict__ if _olds[_k] is not None else {})
            for _an,_av in _attrs.items(): setattr(_fake,_an,_av)
            _sys.modules[_k]=_fake
        try:
            _r=mod.get_tool_definitions()
            return str(_r)
        finally:
            for _k in _olds:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
