'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='probe_gateway_loop_liveness'
    C_FN='cc604_probe_loop_liveness_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, json as _json
        _fake=_types.ModuleType('gateway.shutdown_watchdog')
        class _St:
            st_mtime=0.0
        class _P:
            def stat(self): return _St()
            def read_text(self,encoding=None): return _json.dumps({'pid': int(fx.get('hb_pid') or 0)})
        _fake.get_loop_heartbeat_path=lambda home: _P()
        _saved=_sys.modules.get('gateway.shutdown_watchdog'); _sys.modules['gateway.shutdown_watchdog']=_fake
        try: return str(mod.probe_gateway_loop_liveness(4242))
        finally:
            if _saved is None: _sys.modules.pop('gateway.shutdown_watchdog',None)
            else: _sys.modules['gateway.shutdown_watchdog']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
