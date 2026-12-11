'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='heartbeat_claim'
    C_FN='cc580_heartbeat_claim_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _ctx
        _g=mod.heartbeat_claim.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_resolve_claim_ttl_seconds',lambda ttl: 60)
        _patch('_claimer_id',lambda: 'me1')
        _patch('write_txn',lambda conn: _ctx.nullcontext())
        _patch('_extend_run_claim',lambda conn,task_id,expires: None)
        class _Cur:
            rowcount=int(fx.get('rowcount') or 0)
        class _Conn:
            def execute(self,sql,params=()): return _Cur()
        try: return str(mod.heartbeat_claim(_Conn(),'t1'))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
