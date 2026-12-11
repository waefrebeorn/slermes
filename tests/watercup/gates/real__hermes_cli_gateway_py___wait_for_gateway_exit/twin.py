'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_wait_for_gateway_exit'
    C_FN='cc616_wait_for_gateway_exit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('gateway.status')
        _fake.get_running_pid=lambda: fx.get('pid')
        _fake.get_process_start_time=lambda pid: None
        _saved=_sys.modules.get('gateway.status'); _sys.modules['gateway.status']=_fake
        try: return str(mod._wait_for_gateway_exit(timeout=0.1,force_after=None))
        finally:
            if _saved is None: _sys.modules.pop('gateway.status',None)
            else: _sys.modules['gateway.status']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
