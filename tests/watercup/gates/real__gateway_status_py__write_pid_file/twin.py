'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='write_pid_file'
    C_FN='cc559_write_pid_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _cap={}
        class _P(_pl.Path):
            pass
        _path=_pl.Path(fx.get('path') or '')
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_get_pid_path',lambda: _path)
        _patch('make_user_dir',lambda *a,**kw: None)
        _patch('_write_json_excl',lambda p,rec: _cap.update(rec=rec))
        _patch('_build_pid_record',lambda: {'pid':4242})
        _patch('_clear_running_pid_cache',lambda: None)
        try:
            mod.write_pid_file()
            return f"{_path}|done"
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
