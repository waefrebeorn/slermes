'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='create_task'
    C_FN='cc584_create_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _saved={}
        def _fake_mod(name,**attrs):
            _m=_types.ModuleType(name)
            for _k,_v in attrs.items(): setattr(_m,_k,_v)
            _saved[name]=_sys.modules.get(name); _sys.modules[name]=_m
            return _m
        _fake_mod('hermes_cli.kanban_db_graph',initial_task_state=lambda *a,**kw: None,inherit_creator_origin=lambda *a,**kw: None)
        _fake_mod('hermes_cli.kanban_pr_acceptance',validate_contract=lambda c: c)
        _g=mod.create_task.__globals__
        _saved_g={}
        def _patch(name,val):
            _saved_g[name]=_g.get(name); _g[name]=val
        _patch('_validate_model_override',lambda m,p=None: (m,p))
        _patch('normalize_reasoning_effort',lambda e: e)
        _patch('_canonical_assignee',lambda a: a)
        class _Conn: pass
        try:
            return mod.create_task(_Conn(),title=fx.get('title') or '')
        except ValueError:
            return 'raised:ValueError'
        finally:
            for _n,_v in _saved.items():
                if _v is None: _sys.modules.pop(_n,None)
                else: _sys.modules[_n]=_v
            for _n,_v in _saved_g.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
