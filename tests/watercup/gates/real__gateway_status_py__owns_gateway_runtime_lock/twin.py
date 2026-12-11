'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='owns_gateway_runtime_lock'
    C_FN='cc556_owns_runtime_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('gateway.runtime_ownership')
        class _PO:
            @staticmethod
            def owns(home): return bool(fx.get('owns'))
        _fake.process_ownership=_PO
        _saved=_sys.modules.get('gateway.runtime_ownership'); _sys.modules['gateway.runtime_ownership']=_fake
        _o1=getattr(mod,'_get_process_hermes_home',None)
        if _o1 is not None: mod._get_process_hermes_home=lambda: _pl.Path('C:/home')
        try: return str(mod.owns_gateway_runtime_lock())
        finally:
            if _saved is None: _sys.modules.pop('gateway.runtime_ownership',None)
            else: _sys.modules['gateway.runtime_ownership']=_saved
            if _o1 is not None: mod._get_process_hermes_home=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
