'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_resolve_session_by_name_or_id'
    C_FN='cc654_resolve_session_by_name_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, contextlib as _ctx
        _sess=_types.SimpleNamespace(get=lambda k: None,resolve_by_title=lambda k: None,resolve_id=lambda k: None)
        _db=_types.SimpleNamespace(persistence=_types.SimpleNamespace(sessions=_sess,lineage=_types.SimpleNamespace(tip=lambda i: i)))
        _g=mod._resolve_session_by_name_or_id.__globals__
        _saved=_g.get('_session_db'); _g['_session_db']=lambda: _ctx.contextmanager(lambda: (yield _db))()
        try:
            _r=mod._resolve_session_by_name_or_id(str(fx.get('name')))
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is not None: _g['_session_db']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
