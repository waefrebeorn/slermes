'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_org_baseline_path'
    C_FN='cc497_org_baseline_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl, sys as _sys, types as _types
        _o1=getattr(mod,'_org_dir',None)
        if _o1 is not None: mod._org_dir=lambda: _pl.Path(fx.get('skills_dir') or '') / (fx.get('org_name') or '_org')
        _fake=_types.ModuleType('agent.skill_utils'); _fake.ORG_BASELINE_FILE=fx.get('baseline_file') or '.org_baseline.json'
        _saved=_sys.modules.get('agent.skill_utils'); _sys.modules['agent.skill_utils']=_fake
        try: return str(mod._org_baseline_path(fx.get('org_id') or ''))
        finally:
            if _o1 is not None: mod._org_dir=_o1
            if _saved is None: _sys.modules.pop('agent.skill_utils',None)
            else: _sys.modules['agent.skill_utils']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
