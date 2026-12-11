'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_get_pre_tool_call_directive_details'
    C_FN='cc830_get_pre_tool_call_directive_details_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.lifecycle'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.invoke_hook=lambda *a,**k: []
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'lifecycle',None); _pkg.lifecycle=_fake
        try:
            _r=mod._get_pre_tool_call_directive_details('t1',{})
            return f"{_r.action}|{_r.message}"
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.lifecycle=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
