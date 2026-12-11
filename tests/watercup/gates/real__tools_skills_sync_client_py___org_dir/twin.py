'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_org_dir'
    C_FN='cc495_org_dir_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _pl.Path(fx.get('skills_dir') or '')
        _o2=getattr(mod,'ORG_DIR_NAME',None)
        if _o2 is not None: mod.ORG_DIR_NAME=fx.get('org_name') or '_org'
        try: return str(mod._org_dir())
        finally:
            if _o1 is not None: mod._skills_dir=_o1
            if _o2 is not None: mod.ORG_DIR_NAME=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
