'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='acquire_gateway_runtime_lock'
    C_FN='cc552_acquire_runtime_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        class _Conflict(Exception): pass
        _fake=_types.ModuleType('gateway.runtime_ownership')
        class _PO:
            @staticmethod
            def reserve(homes):
                if fx.get('conflict'): raise _Conflict('held')
        _fake.process_ownership=_PO; _fake.OwnershipConflict=_Conflict
        _saved_mod=_sys.modules.get('gateway.runtime_ownership'); _sys.modules['gateway.runtime_ownership']=_fake
        _o1=getattr(mod,'_get_process_hermes_home',None); _o2=getattr(mod,'_clear_running_pid_cache',None)
        if _o1 is not None: mod._get_process_hermes_home=lambda: _pl.Path('C:/home')
        if _o2 is not None: mod._clear_running_pid_cache=lambda: None
        try: return str(mod.acquire_gateway_runtime_lock())
        finally:
            if _saved_mod is None: _sys.modules.pop('gateway.runtime_ownership',None)
            else: _sys.modules['gateway.runtime_ownership']=_saved_mod
            if _o1 is not None: mod._get_process_hermes_home=_o1
            if _o2 is not None: mod._clear_running_pid_cache=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
