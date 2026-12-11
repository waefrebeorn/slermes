'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='write_runtime_status'
    C_FN='cc559_write_runtime_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        class _W:
            def submit(self,path,payload): return 7
            def wait(self,generation,timeout=None): return bool(fx.get('wait_result'))
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_prepare_runtime_status_update',lambda reload_existing=False,**fields: (_pl.Path('C:/home/gateway_state.json'),{},{}))
        _patch('_get_runtime_status_writer',lambda: _W())
        _patch('_emit_runtime_status_transition',lambda prev,payload: None)
        try: return str(mod.write_runtime_status())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
