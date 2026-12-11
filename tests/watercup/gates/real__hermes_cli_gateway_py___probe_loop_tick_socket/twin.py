'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_probe_loop_tick_socket'
    C_FN='cc602_probe_loop_tick_socket_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('gateway.shutdown_watchdog')
        class _P:
            def is_socket(self): return bool(fx.get('is_socket'))
        _fake.get_loop_tick_socket_path=lambda home,pid: _P()
        _saved=_sys.modules.get('gateway.shutdown_watchdog'); _sys.modules['gateway.shutdown_watchdog']=_fake
        try:
            _r=mod._probe_loop_tick_socket(4242,None)
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is None: _sys.modules.pop('gateway.shutdown_watchdog',None)
            else: _sys.modules['gateway.shutdown_watchdog']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
