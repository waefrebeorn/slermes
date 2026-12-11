'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='sync_status'
    C_FN='cc521_sync_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, copy as _copy
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('sync_feature_enabled',lambda: bool(fx.get('feature')))
        _patch('sync_default_opt_in',lambda: bool(fx.get('opt_in')))
        _patch('resolve_sync_base_url',lambda: fx.get('base_url'))
        def _ri():
            if fx.get('identity_err'): raise mod.SyncInertError('no')
            return _copy.deepcopy(fx.get('identity') or {})
        _patch('resolve_identity',_ri)
        _patch('list_synced_skill_names',lambda: list(fx.get('opted') or []))
        _patch('read_sync_state',lambda: {'head': fx.get('head')})
        def _roi():
            if fx.get('org_err'): raise mod.SyncInertError('no org')
            return _copy.deepcopy(fx.get('org') or {})
        _patch('resolve_org_identity',_roi)
        _patch('list_org_skill_names',lambda: list(fx.get('org_skills') or []))
        _patch('list_locally_modified_org_skills',lambda oid=None: list(fx.get('org_modified') or []))
        try: return _j.dumps(mod.sync_status(),sort_keys=True)
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
