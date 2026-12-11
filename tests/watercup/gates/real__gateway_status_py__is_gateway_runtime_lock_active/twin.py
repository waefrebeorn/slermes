'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='is_gateway_runtime_lock_active'
    C_FN='cc556_lock_active_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        class _P(_pl.Path):
            _flavour=type(_pl.Path()).__class__
            def exists(self): return bool(fx.get('exists'))
        _p=_P('C:/home/gateway.lock')
        _o1=getattr(mod,'owns_gateway_runtime_lock',None); _o2=getattr(mod,'_probe_lock_file',None)
        if _o1 is not None: mod.owns_gateway_runtime_lock=lambda: bool(fx.get('owns'))
        if _o2 is not None: mod._probe_lock_file=lambda handle: bool(fx.get('probe'))
        try: return str(mod.is_gateway_runtime_lock_active(_p))
        finally:
            if _o1 is not None: mod.owns_gateway_runtime_lock=_o1
            if _o2 is not None: mod._probe_lock_file=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
