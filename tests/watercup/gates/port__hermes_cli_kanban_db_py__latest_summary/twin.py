'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='latest_summary'
    C_FN='cc443_latest_summary_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        class _Cur:
            def fetchone(self):
                return {'summary': fx.get('summary')} if fx.get('has_row') else None
        _conn=_types.SimpleNamespace(execute=lambda *a: _Cur())
        _o1=getattr(mod,'latest_summary',None)
        _r=mod.latest_summary(_conn,'t_1')
        return _r if _r is not None else 'None'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
