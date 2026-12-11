'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_attested_pid_exited_cleanly'
    C_FN='cc493_attested_exited_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j
        _led=__import__('gateway.lifecycle_ledger',fromlist=['get_lifecycle_sentinel_path'])
        _o1=getattr(_led,'get_lifecycle_sentinel_path',None)
        class _FakePath:
            def read_text(self,encoding=None):
                if fx.get('oserror'): raise OSError('x')
                if fx.get('bad'): return 'not json'
                return _j.dumps({'pid': fx.get('data_pid'),'create_time': fx.get('sentinel_create'),'phase': fx.get('phase')})
        if _o1 is not None: _led.get_lifecycle_sentinel_path=lambda home: _FakePath()
        _o2=getattr(mod,'_CREATE_TIME_TOLERANCE_S',None)
        if _o2 is not None: mod._CREATE_TIME_TOLERANCE_S=float(fx.get('tol') or 5.0)
        _o3=getattr(mod,'_hermes_home',None)
        if _o3 is not None: mod._hermes_home=lambda: None
        try: return str(mod._attested_pid_exited_cleanly(int(fx.get('pid') or 0), fx.get('create_time')))
        finally:
            if _o1 is not None: _led.get_lifecycle_sentinel_path=_o1
            if _o2 is not None: mod._CREATE_TIME_TOLERANCE_S=_o2
            if _o3 is not None: mod._hermes_home=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
