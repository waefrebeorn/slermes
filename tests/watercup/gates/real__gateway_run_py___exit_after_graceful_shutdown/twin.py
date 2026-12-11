'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_exit_after_graceful_shutdown'
    C_FN='cc1011_exit_after_graceful_shutdown_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, os as _os
        _fakes={}
        _m1=_types.ModuleType('gateway.status'); _m1.remove_pid_file=lambda: None; _m1.release_gateway_runtime_lock=lambda: None; _fakes['gateway.status']=_m1
        _m2=_types.ModuleType('hermes_cli.observability.shared_metrics_process'); _m2.stamp_exit=lambda *a,**k: None; _m2.flush_before_hard_exit=lambda: None; _fakes['hermes_cli.observability.shared_metrics_process']=_m2
        _m3=_types.ModuleType('gateway.lifecycle_ledger'); _m3.mark_exited=lambda *a,**k: None; _fakes['gateway.lifecycle_ledger']=_m3
        _m4=_types.ModuleType('hermes_cli.cpu_profile'); _m4.write_cpu_profile=lambda: None; _fakes['hermes_cli.cpu_profile']=_m4
        _m5=_types.ModuleType('hermes_logging'); _m5.drain_log_queue=lambda **k: None; _fakes['hermes_logging']=_m5
        _saved={k:_sys.modules.get(k) for k in _fakes}
        _sys.modules.update(_fakes)
        _old=_os._exit
        def _fake_exit(code):
            raise SystemExit(code)
        _os._exit=_fake_exit
        try:
            _r=mod._exit_after_graceful_shutdown(3)
            return str(_r)
        except SystemExit as e:
            return 'raised:SystemExit:'+str(e.code)
        finally:
            _os._exit=_old
            for k,v in _saved.items():
                if v is None: _sys.modules.pop(k,None)
                else: _sys.modules[k]=v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
