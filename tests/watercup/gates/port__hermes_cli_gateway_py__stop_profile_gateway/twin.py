'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='stop_profile_gateway'
    C_FN='cc609_stop_profile_gateway_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('gateway.status')
        _fake.get_running_pid=lambda: 4242 if fx.get('running') else None
        _fake.remove_pid_file=lambda: None
        _saved=_sys.modules.get('gateway.status'); _sys.modules['gateway.status']=_fake
        _g=mod.stop_profile_gateway.__globals__
        _saved2=_g.get('_owned_gateway_pid'); _g['_owned_gateway_pid']=lambda: None
        try: return str(mod.stop_profile_gateway())
        finally:
            if _saved2 is not None: _g['_owned_gateway_pid']=_saved2
            if _saved is None: _sys.modules.pop('gateway.status',None)
            else: _sys.modules['gateway.status']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
