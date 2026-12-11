'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_discover_gateway_mcp_tools'
    C_FN='cc994_discover_gateway_mcp_tools_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _aio, contextlib as _cl
        _cfg=_types.SimpleNamespace(multiplex_profiles=False)
        _fakes={}
        _m1=_types.ModuleType('tools.mcp.manager'); _m1.discover_mcp_tools=lambda: None; _fakes['tools.mcp.manager']=_m1
        _m2=_types.ModuleType('tools.mcp.auth'); _m2.suppress_interactive_oauth=lambda: _cl.nullcontext(); _fakes['tools.mcp.auth']=_m2
        _m3=_types.ModuleType('hermes_startup_watchdog'); _m3.report_startup_progress=lambda *a,**k: None; _fakes['hermes_startup_watchdog']=_m3
        _m4=_types.ModuleType('tools.mcp.runtime'); _m4.discovery_pass_lease_seconds=lambda: 1.0; _fakes['tools.mcp.runtime']=_m4
        _saved={k:_sys.modules.get(k) for k in _fakes}
        _sys.modules.update(_fakes)
        try:
            _r=_aio.run(mod._discover_gateway_mcp_tools(_cfg))
            return str(_r)
        finally:
            for k,v in _saved.items():
                if v is None: _sys.modules.pop(k,None)
                else: _sys.modules[k]=v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
