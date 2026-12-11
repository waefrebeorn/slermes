'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='record_start_and_check_storm'
    C_FN='cc562_record_storm_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        class _FakePath:
            def __init__(self): self.parent=_pl.Path('C:/home'); self._data=''
            def exists(self): return bool(fx.get('existing'))
            def read_text(self,encoding=None): return chr(10).join(repr(x) for x in (fx.get('existing') or []))
            def with_suffix(self,suffix):
                _cap=self
                class _T:
                    def write_text(self,text,encoding=None): _cap._data=text
                return _T()
            def __truediv__(self,name): return self
        _home=_FakePath()
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('get_hermes_home',lambda: _home)
        _patch('make_user_dir',lambda *a,**kw: None)
        class _DT:
            @staticmethod
            def now(tz=None):
                class _O:
                    def timestamp(self): return float(fx.get('now') or 0)
                return _O()
        _patch('datetime',_DT)
        _o_replace=getattr(mod.os,'replace',None)
        if _o_replace is not None: mod.os.replace=lambda a,b: None
        try:
            _r=mod.record_start_and_check_storm(max_starts=int(fx.get('max_starts') or 5))
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)
            if _o_replace is not None: mod.os.replace=_o_replace

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
