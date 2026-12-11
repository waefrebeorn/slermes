'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_skill_rel_path'
    C_FN='cc507_skill_rel_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, sys as _sys, types as _types, pathlib as _pl
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        class _Rel:
            def as_posix(self): return fx.get('rel_posix') or ''
        class _Dir:
            def resolve(self): return self
            def relative_to(self,other):
                if fx.get('rel_raises'): raise ValueError('x')
                return _Rel()
        _su=_types.ModuleType('tools.skill_usage')
        _su._find_skill_dir=lambda n: _Dir() if fx.get('found') else None
        _saved=_sys.modules.get('tools.skill_usage'); _sys.modules['tools.skill_usage']=_su
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _pl.Path('C:/skills')
        try:
            _r=mod._skill_rel_path('myskill')
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is None: _sys.modules.pop('tools.skill_usage',None)
            else: _sys.modules['tools.skill_usage']=_saved
            if _o1 is not None: mod._skills_dir=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
