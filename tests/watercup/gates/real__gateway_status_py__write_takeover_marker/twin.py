'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='write_takeover_marker'
    C_FN='cc560_write_takeover_marker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_canonical_hermes_home',lambda p: _pl.Path(str(p)))
        _patch('_get_process_hermes_home',lambda: _pl.Path('C:/home'))
        _patch('_get_process_start_time',lambda pid: fx.get('start'))
        _patch('_get_takeover_marker_path',lambda home=None: _pl.Path('C:/home/takeover.marker'))
        _patch('_write_marker',lambda path,rec: bool(fx.get('result')))
        _patch('_utc_now_iso',lambda: '2026-01-01T00:00:00Z')
        try: return str(mod.write_takeover_marker(4242))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
