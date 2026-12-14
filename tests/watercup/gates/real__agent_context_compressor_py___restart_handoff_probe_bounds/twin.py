'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/context_compressor_window.py'
    PY_FN='_restart_handoff_probe_bounds'
    C_FN='cc484_probe_bounds_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _fn=mod.ContextCompressor._restart_handoff_probe_bounds
        _o1=_fn.__globals__.get('_restart_probe_extra')
        if _o1 is not None: _fn.__globals__['_restart_probe_extra']=lambda: int(fx.get('extra') or 0)
        _obj=mod.ContextCompressor.__new__(mod.ContextCompressor); _obj.protect_first_n=int(fx.get('protect') or 0)
        _msgs=[{'role': fx.get('first_role')}] + [{'role':'user'} for _ in range(max(0,int(fx.get('n') or 0)-1))]
        try: return str(_obj._restart_handoff_probe_bounds(_msgs[:int(fx.get('n') or 0)]))
        finally:
            if _o1 is not None: _fn.__globals__['_restart_probe_extra']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
