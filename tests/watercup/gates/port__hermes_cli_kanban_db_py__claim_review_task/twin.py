'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='claim_review_task'
    C_FN='cc584_claim_review_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _ctx
        _g=mod.claim_review_task.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_parents_satisfied',lambda conn,task_id: bool(fx.get('parents_ok')))
        _patch('_claimer_id',lambda: 'me1')
        _patch('_resolve_claim_ttl_seconds',lambda ttl: 60)
        _patch('write_txn',lambda conn: _ctx.nullcontext())
        _patch('_append_event',lambda *a,**kw: None)
        class _Cur:
            rowcount=0
        class _Conn:
            def execute(self,sql,params=()): return _Cur()
        try:
            _r=mod.claim_review_task(_Conn(),'t1')
            return str(type(_r).__name__) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
