'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='org_skill_is_locally_modified'
    C_FN='cc510_org_modified_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        class _Dest:
            def is_dir(self): return bool(fx.get('is_dir'))
            def __truediv__(self,name): return self
        class _Root:
            def __truediv__(self,name): return _Dest()
        _o1=getattr(mod,'_org_dir',None)
        if _o1 is not None: mod._org_dir=lambda: _Root()
        _o2=getattr(mod,'_read_org_baseline',None)
        if _o2 is not None: mod._read_org_baseline=lambda oid: {'rel1': {'fingerprint': fx.get('recorded')}}
        _o3=getattr(mod,'_skill_dir_fingerprint',None)
        if _o3 is not None: mod._skill_dir_fingerprint=lambda dest: fx.get('fingerprint') or ''
        try: return str(mod.org_skill_is_locally_modified('rel1','org1'))
        finally:
            if _o1 is not None: mod._org_dir=_o1
            if _o2 is not None: mod._read_org_baseline=_o2
            if _o3 is not None: mod._skill_dir_fingerprint=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
