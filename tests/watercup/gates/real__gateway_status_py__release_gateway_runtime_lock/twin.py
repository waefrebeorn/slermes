'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='release_gateway_runtime_lock'
    C_FN='cc555_release_runtime_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _cap={'closed':False}
        _fake=_types.ModuleType('gateway.runtime_ownership')
        class _PO:
            @staticmethod
            def close(): _cap['closed']=True
        _fake.process_ownership=_PO
        _saved=_sys.modules.get('gateway.runtime_ownership'); _sys.modules['gateway.runtime_ownership']=_fake
        _o1=getattr(mod,'_clear_running_pid_cache',None)
        if _o1 is not None: mod._clear_running_pid_cache=lambda: None
        try:
            mod.release_gateway_runtime_lock()
            return 'done'
        finally:
            if _saved is None: _sys.modules.pop('gateway.runtime_ownership',None)
            else: _sys.modules['gateway.runtime_ownership']=_saved
            if _o1 is not None: mod._clear_running_pid_cache=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
