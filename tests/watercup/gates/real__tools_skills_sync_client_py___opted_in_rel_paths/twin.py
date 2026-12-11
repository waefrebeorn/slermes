'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_opted_in_rel_paths'
    C_FN='cc518_opted_in_paths_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl
        _o1=getattr(mod,'list_synced_skill_names',None)
        if _o1 is not None: mod.list_synced_skill_names=lambda: list(fx.get('names') or [])
        _o2=getattr(mod,'_skill_rel_path',None)
        def _srp(name):
            _v=(fx.get('rels') or {}).get(name)
            return _pl.PurePosixPath(_v) if _v is not None else None
        if _o2 is not None: mod._skill_rel_path=_srp
        try: return str(mod._opted_in_rel_paths())
        finally:
            if _o1 is not None: mod.list_synced_skill_names=_o1
            if _o2 is not None: mod._skill_rel_path=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
