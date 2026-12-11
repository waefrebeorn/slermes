'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='list_locally_modified_org_skills'
    C_FN='cc510_list_modified_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('agent.skill_utils'); _fake.read_active_org_id=lambda skills_dir: fx.get('active')
        _saved=_sys.modules.get('agent.skill_utils'); _sys.modules['agent.skill_utils']=_fake
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _pl.Path('C:/skills')
        _o2=getattr(mod,'_read_org_baseline',None)
        if _o2 is not None: mod._read_org_baseline=lambda oid: {k: {} for k in (fx.get('keys') or [])}
        _o3=getattr(mod,'org_skill_is_locally_modified',None)
        if _o3 is not None: mod.org_skill_is_locally_modified=lambda rel,oid: rel in (fx.get('modified') or [])
        try: return str(mod.list_locally_modified_org_skills(fx.get('org_id')))
        finally:
            if _saved is None: _sys.modules.pop('agent.skill_utils',None)
            else: _sys.modules['agent.skill_utils']=_saved
            if _o1 is not None: mod._skills_dir=_o1
            if _o2 is not None: mod._read_org_baseline=_o2
            if _o3 is not None: mod.org_skill_is_locally_modified=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
