'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='gc_worker_logs'
    C_FN='cc579_gc_worker_logs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _P:
            def exists(self): return bool(fx.get('exists'))
        _g=mod.gc_worker_logs.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_retention_seconds',lambda s: int(s))
        _patch('worker_logs_dir',lambda board=None: _P())
        _patch('unlink_files_older_than',lambda d,pat,secs: int(fx.get('count') or 0))
        try: return str(mod.gc_worker_logs())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
