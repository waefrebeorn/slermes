'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_skill_trees_of_root'
    C_FN='cc513_skill_trees_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        class _Client:
            def get_tree_json(self,h): return {'entries': (fx.get('trees') or {}).get(h) or []}
        _o1=getattr(mod,'KIND_BLOB',None); _o2=getattr(mod,'KIND_TREE',None)
        if _o1 is not None: mod.KIND_BLOB='blob'
        if _o2 is not None: mod.KIND_TREE='tree'
        try: return _j.dumps(mod._skill_trees_of_root(_Client(), fx.get('root') or ''),sort_keys=True)
        finally:
            if _o1 is not None: mod.KIND_BLOB=_o1
            if _o2 is not None: mod.KIND_TREE=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
