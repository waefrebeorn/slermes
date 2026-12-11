'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='delete_attachment'
    C_FN='cc585_delete_attachment_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _ctx
        _g=mod.delete_attachment.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('write_txn',lambda conn: _ctx.nullcontext())
        _patch('get_attachment',lambda conn,aid: None)
        class _Conn: pass
        try:
            _r=mod.delete_attachment(_Conn(),7)
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
