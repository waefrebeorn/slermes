'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_shutdown_mcp_servers_nonblocking'
    C_FN='cc996_shutdown_mcp_servers_nonblocking_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _aio, contextlib as _cl
        import tui_gateway.launch_profile_policy as _lp
        _fakes={}
        _m1=_types.ModuleType('tools.mcp.runtime'); _m1.shutdown_mcp_servers=lambda **k: None; _fakes['tools.mcp.runtime']=_m1
        _m2=_types.ModuleType('tools.mcp.models'); _m2.current_registry_scope=lambda: 's1'; _fakes['tools.mcp.models']=_m2
        _saved={k:_sys.modules.get(k) for k in _fakes}
        _sys.modules.update(_fakes)
        _old=getattr(_lp,'launch_profile_scope_if_multiplexed',None)
        _lp.launch_profile_scope_if_multiplexed=lambda: _cl.nullcontext()
        try:
            _r=_aio.run(mod._shutdown_mcp_servers_nonblocking())
            return str(_r)
        finally:
            if _old is None: del _lp.launch_profile_scope_if_multiplexed
            else: _lp.launch_profile_scope_if_multiplexed=_old
            for k,v in _saved.items():
                if v is None: _sys.modules.pop(k,None)
                else: _sys.modules[k]=v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
