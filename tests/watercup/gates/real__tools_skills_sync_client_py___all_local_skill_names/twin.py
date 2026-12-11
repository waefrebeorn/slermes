'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_all_local_skill_names'
    C_FN='cc506_all_local_names_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, sys as _sys, types as _types
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        class _Parent:
            def __init__(self,name): self.name=name
        class _MD:
            def __init__(self,dir_name,idx): self.parent=_Parent(dir_name); self._idx=idx
            def is_symlink(self): return self._idx==int(fx.get('symlink_idx') if fx.get('symlink_idx') is not None else -1)
        class _Root:
            def exists(self): return bool(fx.get('exists'))
            def rglob(self,pat): return [_MD(e[0],i) for i,e in enumerate(fx.get('entries') or [])]
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _Root()
        _su=_types.ModuleType('tools.skill_usage')
        def _rsn(path,fallback):
            if fx.get('read_raises'): raise RuntimeError('x')
            for e in (fx.get('entries') or []):
                if e[0]==path.parent.name: return e[1] or fallback
            return fallback
        _su._read_skill_name=_rsn
        _saved=_sys.modules.get('tools.skill_usage'); _sys.modules['tools.skill_usage']=_su
        try: return str(mod._all_local_skill_names())
        finally:
            if _o1 is not None: mod._skills_dir=_o1
            if _saved is None: _sys.modules.pop('tools.skill_usage',None)
            else: _sys.modules['tools.skill_usage']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
