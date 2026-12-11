'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_legacy_sync_state_path'
    C_FN='cc494_legacy_state_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes-hermes-profile__not-a-repo/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _pl.Path(fx.get('skills_dir') or '')
        try: return str(mod._legacy_sync_state_path())
        finally:
            if _o1 is not None: mod._skills_dir=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
