'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_show_tool_availability_warnings'
    C_FN='cc784_show_tool_availability_warnings_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _defs={'tools.schemas':{'check_tool_availability':lambda: ([],[])},'hermes_cli.tool_availability_notices':{'current_terminal_backend':lambda: '','filter_to_enabled_toolsets':lambda u,e,r: [],'tool_availability_warning_lines':lambda u,terminal_reason=None: []},'tools.terminal_tool':{'terminal_backend_unavailable_reason':lambda *a,**k: ''},'tools.toolsets':{'resolve_toolset':lambda *a,**k: []}}
        _olds={}
        for _k,_attrs in _defs.items():
            _olds[_k]=_sys.modules.get(_k)
            _fake=_types.ModuleType(_k)
            for _an,_av in _attrs.items(): setattr(_fake,_an,_av)
            _sys.modules[_k]=_fake
        try:
            mod.HermesCLI._show_tool_availability_warnings(_types.SimpleNamespace(enabled_toolsets=[]))
            return 'done'
        finally:
            for _k in _olds:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
