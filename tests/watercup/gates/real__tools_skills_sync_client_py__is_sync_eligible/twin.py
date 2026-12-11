'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='is_sync_eligible'
    C_FN='cc504_is_eligible_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import sys as _sys, types as _types, pathlib as _pl
        _su=_types.ModuleType('tools.skill_usage')
        _su.is_bundled=lambda n: bool(fx.get('bundled'))
        _su.is_hub_installed=lambda n: bool(fx.get('hub'))
        class _Rel:
            parts=('_org',) if fx.get('rel_org') else ('mine',)
        class _Dir:
            def resolve(self): return self
            def relative_to(self,other):
                if fx.get('rel_raises'): raise ValueError('x')
                return _Rel()
        _su._find_skill_dir=lambda n: _Dir() if fx.get('found') else None
        _sv=_types.ModuleType('agent.skill_utils')
        _sv.is_external_skill_path=lambda p: bool(fx.get('external'))
        _s1=_sys.modules.get('tools.skill_usage'); _s2=_sys.modules.get('agent.skill_utils')
        _sys.modules['tools.skill_usage']=_su; _sys.modules['agent.skill_utils']=_sv
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _pl.Path('C:/skills')
        _o2=getattr(mod,'ORG_DIR_NAME',None)
        if _o2 is not None: mod.ORG_DIR_NAME='_org'
        try: return str(mod.is_sync_eligible('s1'))
        finally:
            if _s1 is None: _sys.modules.pop('tools.skill_usage',None)
            else: _sys.modules['tools.skill_usage']=_s1
            if _s2 is None: _sys.modules.pop('agent.skill_utils',None)
            else: _sys.modules['agent.skill_utils']=_s2
            if _o1 is not None: mod._skills_dir=_o1
            if _o2 is not None: mod.ORG_DIR_NAME=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
