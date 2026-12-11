'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='acquire_scoped_lock'
    C_FN='cc553_acquire_scoped_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_get_scope_lock_path',lambda scope,identity: _pl.Path('C:/locks/x.lock'))
        _patch('_acquire_scoped_lock_at',lambda path,scope,identity,metadata: (bool(fx.get('acquired')),None))
        _patch('unusable_lock_dir_recovered',lambda p: None)
        try: return str(mod.acquire_scoped_lock('tg','id1'))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
