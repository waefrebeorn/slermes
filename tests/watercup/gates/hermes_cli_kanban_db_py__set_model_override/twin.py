'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='set_model_override'
    C_FN='cc580_set_model_override_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.set_model_override.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_validate_model_override',lambda model,provider=None: (model,provider))
        _patch('_set_task_override',lambda *a,**kw: bool(fx.get('result')))
        class _Conn: pass
        try: return str(mod.set_model_override(_Conn(),'t1','gpt-x','prov1'))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
