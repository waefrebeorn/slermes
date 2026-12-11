'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='list_org_skill_names'
    C_FN='cc519_list_org_names_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, sys as _sys, types as _types, pathlib as _pl
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        _fake=_types.ModuleType('agent.skill_utils'); _fake.read_active_org_id=lambda skills_dir: fx.get('active')
        _saved=_sys.modules.get('agent.skill_utils'); _sys.modules['agent.skill_utils']=_fake
        class _Rel:
            def __init__(self,s): self._s=s; self.parts=tuple(s.split('/')) if s else ()
            def __str__(self): return self._s
        class _Parent:
            def __init__(self,rel): self._rel=rel
            def relative_to(self,other): return _Rel(self._rel)
        class _MD:
            def __init__(self,rel): self.parent=_Parent(rel)
        class _OrgRoot:
            def is_dir(self): return bool(fx.get('org_is_dir'))
            def rglob(self,pat): return [_MD(r) for r in (fx.get('rels') or [])]
        class _OrgDir:
            def __truediv__(self,name): return _OrgRoot()
        _o1=getattr(mod,'_skills_dir',None); _o2=getattr(mod,'_org_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _pl.Path('C:/skills')
        if _o2 is not None: mod._org_dir=lambda: _OrgDir()
        try: return str(mod.list_org_skill_names())
        finally:
            if _saved is None: _sys.modules.pop('agent.skill_utils',None)
            else: _sys.modules['agent.skill_utils']=_saved
            if _o1 is not None: mod._skills_dir=_o1
            if _o2 is not None: mod._org_dir=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
