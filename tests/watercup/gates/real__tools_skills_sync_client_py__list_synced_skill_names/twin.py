'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='list_synced_skill_names'
    C_FN='cc505_list_synced_names_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, sys as _sys, types as _types
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        _su=_types.ModuleType('tools.skill_usage'); _su.load_usage=lambda: fx.get('usage') or {}
        _saved=_sys.modules.get('tools.skill_usage'); _sys.modules['tools.skill_usage']=_su
        _o_opts=getattr(mod,'sync_default_opt_in',None)
        if _o_opts is not None: mod.sync_default_opt_in=lambda: bool(fx.get('opt_out'))
        _o_all=getattr(mod,'_all_local_skill_names',None)
        if _o_all is not None: mod._all_local_skill_names=lambda: list(fx.get('eligible') or [])
        _o_elig=getattr(mod,'is_sync_eligible',None)
        if _o_elig is not None: mod.is_sync_eligible=lambda n: n in (fx.get('eligible') or [])
        try: return str(mod.list_synced_skill_names())
        finally:
            if _saved is None: _sys.modules.pop('tools.skill_usage',None)
            else: _sys.modules['tools.skill_usage']=_saved
            if _o_opts is not None: mod.sync_default_opt_in=_o_opts
            if _o_all is not None: mod._all_local_skill_names=_o_all
            if _o_elig is not None: mod.is_sync_eligible=_o_elig

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
